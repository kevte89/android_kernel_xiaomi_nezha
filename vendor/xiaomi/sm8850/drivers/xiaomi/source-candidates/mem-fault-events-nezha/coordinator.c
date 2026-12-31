// SPDX-License-Identifier: GPL-2.0
/* Nezha memory fault event protocol. Original module author: Xiaomi. */
#define pr_fmt(fmt) "mem_fault_events: " fmt

#include <linux/completion.h>
#include <linux/err.h>
#include <linux/interrupt.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/kthread.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/slab.h>
#include <linux/sched/task.h>
#include <linux/spinlock.h>
#include <linux/sysfs.h>
#include <linux/timekeeping.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <miev/mievent.h>

#include "mem_fault_events.h"

#define CALLBACK_SLOTS 5
#define DEFAULT_TIMEOUT_SECONDS 30
#define MAX_TIMEOUT_SECONDS 3600
#define MAX_TEST_THREADS 16
#define FAULT_EVENT_ID 902006702

enum dump_state {
	DUMP_IDLE,
	DUMP_PENDING,
	DUMP_COMPLETING,
};

struct dump_request {
	int event_code;
	void *data;
	void (*callback)(void *data, int error);
};

struct callback_work {
	struct work_struct work;
	void (*callback)(void *data, int error);
	void *data;
	bool occupied;
};

static DEFINE_SPINLOCK(event_lock);
static DEFINE_MUTEX(read_mutex);
static DECLARE_WAIT_QUEUE_HEAD(event_wait_queue);
static struct callback_work callback_pool[CALLBACK_SLOTS];
static struct dump_request current_request;
static enum dump_state current_state;
static bool event_notify_ready;
static bool module_exiting;
static unsigned int callback_cursor;
static struct delayed_work timeout_work;
static struct kobject *mem_fault_kobj;

static const char * const fault_event_param_names[] = {
	"TargetSize", "RefillTime", "FromPool", "TotalReleased", "BypassReleased",
	"DirectFree", "BFree", "BActiveAnon", "BInactiveAnon", "BActiveFile",
	"BInactiveFile", "BFreeSwap", "BFileDirty", "BAnonMapped", "BFileMapped",
	"AFree", "AActiveAnon", "AInactiveAnon", "AActiveFile", "AInactiveFile",
	"AFreeSwap", "AFileDirty", "AAnonMapped", "AFileMapped",
};

static void callback_work_handler(struct work_struct *work)
{
	struct callback_work *entry = container_of(work, struct callback_work, work);
	unsigned long flags;

	entry->callback(entry->data, -1);
	spin_lock_irqsave(&event_lock, flags);
	entry->callback = NULL;
	entry->data = NULL;
	entry->occupied = false;
	spin_unlock_irqrestore(&event_lock, flags);
}

/* event_lock is held. Successful requests retain their slot until callback end. */
static int schedule_busy_callback(void *data, void (*callback)(void *, int))
{
	struct callback_work *entry;
	unsigned int i, index;

	for (i = 0; i < CALLBACK_SLOTS; i++) {
		index = (callback_cursor + i) % CALLBACK_SLOTS;
		entry = &callback_pool[index];
		if (entry->occupied)
			continue;
		entry->occupied = true;
		entry->data = data;
		entry->callback = callback;
		callback_cursor = (index + 1) % CALLBACK_SLOTS;
		queue_work(system_wq, &entry->work);
		return 0;
	}
	pr_warn_ratelimited("callback pool exhausted\n");
	return -EBUSY;
}

static bool take_dump_request(struct dump_request *request)
{
	if (current_state != DUMP_PENDING)
		return false;
	*request = current_request;
	current_request.data = NULL;
	current_request.callback = NULL;
	current_state = DUMP_COMPLETING;
	WRITE_ONCE(event_notify_ready, false);
	return true;
}

static void complete_dump_request(struct dump_request *request, int error)
{
	unsigned long flags;

	request->callback(request->data, error);
	spin_lock_irqsave(&event_lock, flags);
	current_state = DUMP_IDLE;
	spin_unlock_irqrestore(&event_lock, flags);
}

static void timeout_work_handler(struct work_struct *work)
{
	struct dump_request request;
	unsigned long flags;
	bool acquired;

	spin_lock_irqsave(&event_lock, flags);
	acquired = take_dump_request(&request);
	spin_unlock_irqrestore(&event_lock, flags);
	if (acquired) {
		pr_err("dumpTrace timeout for event_code %d\n", request.event_code);
		complete_dump_request(&request, -2);
	}
}

int dump_trace_and_send_event(int event_code, int timeout_second,
		void *private_data, void (*callback)(void *private_data, int error_code))
{
	unsigned long flags;
	int ret = 0;

	if (in_hardirq() || in_nmi())
		return -EACCES;
	if (!callback || timeout_second < -1 || timeout_second > MAX_TIMEOUT_SECONDS)
		return -EINVAL;
	if (timeout_second == -1)
		timeout_second = DEFAULT_TIMEOUT_SECONDS;
	spin_lock_irqsave(&event_lock, flags);
	if (module_exiting) {
		ret = -ESHUTDOWN;
	} else if (current_state != DUMP_IDLE || !mutex_is_locked(&read_mutex)) {
		ret = schedule_busy_callback(private_data, callback);
	} else {
		current_request.event_code = event_code;
		current_request.data = private_data;
		current_request.callback = callback;
		current_state = DUMP_PENDING;
		WRITE_ONCE(event_notify_ready, true);
		queue_delayed_work(system_wq, &timeout_work, timeout_second * HZ);
	}
	spin_unlock_irqrestore(&event_lock, flags);
	if (!ret)
		wake_up_interruptible(&event_wait_queue);
	return ret;
}
EXPORT_SYMBOL_GPL(dump_trace_and_send_event);

static ssize_t mem_event_notify_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	unsigned long flags;
	ssize_t ret;

	if (READ_ONCE(event_notify_ready) || !mutex_trylock(&read_mutex))
		return -EBUSY;
	ret = wait_event_interruptible(event_wait_queue,
		READ_ONCE(event_notify_ready) || READ_ONCE(module_exiting));
	if (ret)
		goto unlock;
	spin_lock_irqsave(&event_lock, flags);
	if (module_exiting)
		ret = -ESHUTDOWN;
	else if (event_notify_ready)
		ret = sysfs_emit(buf, "%d\n", current_request.event_code);
	else
		ret = 0;
	spin_unlock_irqrestore(&event_lock, flags);
unlock:
	mutex_unlock(&read_mutex);
	return ret;
}

static ssize_t mem_event_notify_store(struct kobject *kobj,
		struct kobj_attribute *attr, const char *buf, size_t count)
{
	struct dump_request request;
	unsigned long flags;
	int event_code, error;
	bool acquired;

	if (sscanf(buf, "%d %d", &event_code, &error) != 2)
		return -EINVAL;
	spin_lock_irqsave(&event_lock, flags);
	acquired = current_state == DUMP_PENDING &&
		current_request.event_code == event_code && take_dump_request(&request);
	spin_unlock_irqrestore(&event_lock, flags);
	if (!acquired)
		return -EINVAL;
	cancel_delayed_work_sync(&timeout_work);
	complete_dump_request(&request, error);
	return count;
}

struct fault_event_data {
	time64_t timestamp;
	unsigned int num_params;
	int params[ARRAY_SIZE(fault_event_param_names)];
};

static void send_misight_event_callback(void *data, int error)
{
	struct fault_event_data *fault = data;
	struct misight_mievent *event;
	unsigned int i;
	int ret;

	pr_info("dumpTrace completed with error_code=%d, sending MiSight event\n", error);
	event = cdev_tevent_alloc(FAULT_EVENT_ID);
	if (!event) {
		pr_err("cannot allocate MiSight event\n");
		goto free_data;
	}
	for (i = 0; i < fault->num_params; i++) {
		ret = cdev_tevent_add_int(event, fault_event_param_names[i], fault->params[i]);
		if (ret < 0)
			goto destroy_event;
	}
	event->time = fault->timestamp;
	ret = cdev_tevent_write(event);
destroy_event:
	if (ret < 0)
		pr_err("cannot send MiSight fault event: %d\n", ret);
	cdev_tevent_destroy(event);
free_data:
	kfree(fault);
}

static int submit_test_event(unsigned int num_params, const int *params)
{
	struct fault_event_data *fault;
	int ret;

	fault = kzalloc(sizeof(*fault), GFP_KERNEL);
	if (!fault)
		return -ENOMEM;
	fault->timestamp = ktime_get_real_seconds();
	fault->num_params = num_params;
	memcpy(fault->params, params, num_params * sizeof(*params));
	ret = dump_trace_and_send_event(FAULT_EVENT_ID, -1, fault,
				       send_misight_event_callback);
	if (ret)
		kfree(fault);
	return ret;
}

struct test_thread_data {
	struct completion *start;
	struct completion done;
	const int *params;
	unsigned int num_params;
	int result;
};

static int concurrent_test_thread_fn(void *data)
{
	struct test_thread_data *thread = data;

	wait_for_completion(thread->start);
	thread->result = submit_test_event(thread->num_params, thread->params);
	complete(&thread->done);
	return 0;
}

static int run_concurrent_test(unsigned int threads, unsigned int num_params,
			       const int *params)
{
	struct test_thread_data *data;
	struct task_struct *task;
	struct task_struct *tasks[MAX_TEST_THREADS];
	DECLARE_COMPLETION_ONSTACK(start);
	unsigned int i, started = 0;
	int ret = 0;

	if (!threads || threads > MAX_TEST_THREADS)
		return -EINVAL;
	data = kcalloc(threads, sizeof(*data), GFP_KERNEL);
	if (!data)
		return -ENOMEM;
	for (i = 0; i < threads; i++) {
		data[i].start = &start;
		data[i].params = params;
		data[i].num_params = num_params;
		init_completion(&data[i].done);
		task = kthread_run(concurrent_test_thread_fn, &data[i], "fault_test_%u", i);
		if (IS_ERR(task)) {
			ret = PTR_ERR(task);
			break;
		}
		get_task_struct(task);
		tasks[started++] = task;
	}
	complete_all(&start);
	for (i = 0; i < started; i++) {
		wait_for_completion(&data[i].done);
		kthread_stop(tasks[i]);
		put_task_struct(tasks[i]);
		if (!ret && data[i].result)
			ret = data[i].result;
	}
	kfree(data);
	return ret;
}

static ssize_t trigger_fault_event_show(struct kobject *kobj,
		struct kobj_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "Usage:\n"
		"  Single: echo '0 p1 p2 ... pN' > trigger_fault_event\n"
		"  Concurrent: echo 'T p1 p2 ... pN' > trigger_fault_event (max %u threads)\n"
		"  Event %u: up to %zu parameters\n",
		MAX_TEST_THREADS, FAULT_EVENT_ID, ARRAY_SIZE(fault_event_param_names));
}

static ssize_t trigger_fault_event_store(struct kobject *kobj,
		struct kobj_attribute *attr, const char *buf, size_t count)
{
	int params[ARRAY_SIZE(fault_event_param_names)];
	unsigned int num_params = 0;
	char *copy, *cursor, *token;
	bool first = true;
	int value, threads = 0, ret = -EINVAL;

	copy = kstrndup(buf, count, GFP_KERNEL);
	if (!copy)
		return -ENOMEM;
	cursor = copy;
	while ((token = strsep(&cursor, " \t\n")) != NULL) {
		if (!*token)
			continue;
		if (kstrtoint(token, 10, &value))
			goto out;
		if (first) {
			threads = value;
			first = false;
		} else {
			if (num_params == ARRAY_SIZE(params))
				goto out;
			params[num_params++] = value;
		}
	}
	if (!num_params)
		goto out;
	ret = threads < 1 ? submit_test_event(num_params, params) :
		run_concurrent_test(threads, num_params, params);
out:
	kfree(copy);
	return ret ? ret : count;
}

static struct kobj_attribute mem_event_notify_attr =
	__ATTR(mem_event_notify, 0660, mem_event_notify_show, mem_event_notify_store);
static struct kobj_attribute trigger_fault_event_attr =
	__ATTR(trigger_fault_event, 0660, trigger_fault_event_show, trigger_fault_event_store);
static struct attribute *mem_fault_attrs[] = {
	&mem_event_notify_attr.attr,
	&trigger_fault_event_attr.attr,
	NULL,
};
static const struct attribute_group mem_fault_group = { .attrs = mem_fault_attrs };

static int __init mem_fault_events_init(void)
{
	unsigned int i;
	int ret;

	for (i = 0; i < CALLBACK_SLOTS; i++)
		INIT_WORK(&callback_pool[i].work, callback_work_handler);
	INIT_DELAYED_WORK(&timeout_work, timeout_work_handler);
	mem_fault_kobj = kobject_create_and_add("mem_fault_events", kernel_kobj);
	if (!mem_fault_kobj)
		return -ENOMEM;
	ret = sysfs_create_group(mem_fault_kobj, &mem_fault_group);
	if (ret) {
		kobject_put(mem_fault_kobj);
		return ret;
	}
	return 0;
}

static void __exit mem_fault_events_exit(void)
{
	struct dump_request request;
	unsigned long flags;
	unsigned int i;
	bool acquired;

	spin_lock_irqsave(&event_lock, flags);
	WRITE_ONCE(module_exiting, true);
	acquired = take_dump_request(&request);
	spin_unlock_irqrestore(&event_lock, flags);
	wake_up_interruptible_all(&event_wait_queue);
	cancel_delayed_work_sync(&timeout_work);
	if (acquired)
		complete_dump_request(&request, -4);
	sysfs_remove_group(mem_fault_kobj, &mem_fault_group);
	for (i = 0; i < CALLBACK_SLOTS; i++)
		flush_work(&callback_pool[i].work);
	kobject_put(mem_fault_kobj);
}

module_init(mem_fault_events_init);
module_exit(mem_fault_events_exit);
MODULE_LICENSE("GPL v2");
MODULE_DESCRIPTION("Memory Fault Events Coordinator");
MODULE_AUTHOR("Xiaomi (original protocol); kevte89 (Nezha source port)");
