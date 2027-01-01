"""Compare Monitor.inspect CPU costs on a running board, without issuing an RPC."""
import runpy
from statistics import median
import sys
import time

if __name__ == '__main__':
    old, new = [runpy.run_path(path)['Monitor']() for path in sys.argv[1:]]
    for monitor in old, new:
        if monitor.inspect(initial=True):
            raise RuntimeError('expected live RW system')
    samples = [[], []]
    for i in range(48):
        time.sleep(.25)
        for n in (i%2, 1-i%2):
            monitor = (old, new)[n]
            start = time.thread_time_ns()
            ready = monitor.inspect()
            samples[n].append((time.thread_time_ns()-start)/1000)
            if ready:
                raise RuntimeError('unexpected RO')
    for name, data in zip(('base','candidate'), samples):
        print(name, len(data), 'median_us', round(median(data)), 'max_us', round(max(data)))
