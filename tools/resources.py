#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
import os
from pathlib import Path
stats = {k.rstrip(':'): int(v.split()[0]) * 1024
         for k, v in (line.split(':', 1) for line in Path('/proc/meminfo').read_text().splitlines())}
available = stats['MemAvailable']
groups = [(Path('/sys/fs/cgroup'), '', 'memory.max', 'memory.current')]
for line in Path('/proc/self/cgroup').read_text().splitlines():
    _, controllers, group = line.split(':', 2)
    if not controllers:
        groups.append((Path('/sys/fs/cgroup'), group.lstrip('/'), 'memory.max', 'memory.current'))
    elif 'memory' in controllers.split(','):
        groups.append((Path('/sys/fs/cgroup/memory'), group.lstrip('/'),
                       'memory.limit_in_bytes', 'memory.usage_in_bytes'))
for base, group, limit_name, used_name in groups:
    directory = base / group
    while directory == base or base in directory.parents:
        try:
            limit = (directory / limit_name).read_text().strip()
            if limit != 'max':
                cache = dict(line.split() for line in (directory / 'memory.stat').read_text().splitlines())
                reclaimable = int(cache.get('total_inactive_file', cache.get('inactive_file', '0')))
                available = min(available, int(limit) - int((directory / used_name).read_text()) + reclaimable)
        except FileNotFoundError:
            pass
        directory = directory.parent
mb = available // (1024 * 1024)
if mb < 8192:
    raise SystemExit('Less than 8 GiB headroom for GKI compilation/linking; retry with fewer concurrent heavy jobs')
print(min(len(os.sched_getaffinity(0)), max(1, mb // 1024)), max(1024, mb // 5120 * 512), mb * 7 // 10)
