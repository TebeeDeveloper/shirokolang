import time

start = time.perf_counter_ns()

for i in range(0, 1000000): pass

end = time.perf_counter_ns() - start

print(f"Thoi gian 1 trieu vong lap: {end} ns")
