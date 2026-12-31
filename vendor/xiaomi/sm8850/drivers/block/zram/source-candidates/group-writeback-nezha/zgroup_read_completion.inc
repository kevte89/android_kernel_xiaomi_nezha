/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Nezha single-I/O fault completion path. Include in the paired zgroup_wb.c
 * after zgroup_decrypt_pages(), zgroup_io_crypt() and zgroup_read_wq.
 * Only the heap-owned fault request path may use this completion callback.
 */
static void zgroup_read_endio_work(struct work_struct *work)
{
	struct zgroup_req *req = container_of(work, struct zgroup_req, work);
	struct zgroup_io *zio = req->zio;

	if (!zio->status)
		zio->status = zgroup_decrypt_pages(zio);
	complete_all(&zio->wait);
	zgroup_free_fault_req(req);
}

static void zgroup_read_endio(struct bio *bio)
{
	struct zgroup_req *req = bio->bi_private;
	struct zgroup_io *zio = req->zio;

	atomic_cmpxchg(&zio->step, ZIO_INFLIGHT, ZIO_COMPLETE);
	if (bio->bi_status)
		zio->status = blk_status_to_errno(bio->bi_status);

	if (zgroup_io_crypt(zio)) {
		INIT_WORK(&req->work, zgroup_read_endio_work);
		queue_work(zgroup_read_wq, &req->work);
	} else {
		complete_all(&zio->wait);
		zgroup_free_fault_req(req);
	}
	bio_put(bio);
}
