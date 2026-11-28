"""Report CPU and elapsed time of a rescue GPU run, excluding old logdump data."""

import argparse
from collections import Counter
from pathlib import Path
import re
from statistics import median


def summarize(values):
    ordered = sorted(values)
    return f"median {median(ordered):.1f}, p90 {ordered[(9 * len(ordered) - 1) // 10]:.1f}, max {ordered[-1]:.1f}"



def replay_performance(text):
    """Compare the two deterministic sets of alternating horizontal swipes."""
    injected = {(int(x), int(y), int(at)) for x, y, at in re.findall(
        r"^.*?tl: p 1 \d+ (\d+) (\d+) \d+ (\d+)\b", text, re.M)}
    left, right, middle = 9830, 55705, 32768  # rwtouch converts normalized positions to 16-bit coordinates
    swipes = sorted((at, x) for x, y, at in injected if y == middle and x in (left, right))
    if not swipes:
        print("No replay swipes observed")
        return
    swapped = {int(sid) for sid in re.findall(r"tl: s (\d+) at \d+", text)}
    presented = {(int(sid), int(done)) for sid, done in re.findall(
        r"tl: v (\d+) \S+ \d+ \S+ \d+ \S+ (\d+)", text) if int(sid) in swapped}
    times = sorted(done for _, done in presented)
    print(f"Replay: {len(swipes)}/8 horizontal swipes observed, {len(times)} swap/present pairs in log")
    first = []
    intervals = []
    empty = 0
    for i, (start, x) in enumerate(swipes):
        end = start + 2_500_000
        shown = [at for at in times if start <= at < end]
        gaps = [b - a for a, b in zip(shown, shown[1:])]
        direction = "left" if x == right else "right"
        if not shown:
            empty += 1
            print(f"  {i + 1} {direction} at {start / 1e6:.3f} s: no matched frames within 2.5 s")
            continue
        first.append(shown[0] - start)
        intervals.extend(gaps)
        highest = f"{max(gaps) / 1000:.1f} ms" if gaps else "unavailable"
        print(f"  {i + 1} {direction} at {start / 1e6:.3f} s: {len(shown)} frames, "
              f"first {first[-1] / 1000:.1f} ms, largest gap {highest}")
    if first:
        print(f"First recorded panel frame after replay touch (ms): {summarize([x / 1000 for x in first])}")
    if intervals:
        print(f"Replay gaps including pauses ({len(intervals)} intervals, ms): "
              f"{summarize([x / 1000 for x in intervals])}")
        print(f"  >=100 ms: {sum(gap >= 100_000 for gap in intervals)}/{len(intervals)}")
    expected = [right, left] * 4
    if empty or [x for _, x in swipes] != expected:
        print("Replay incomplete or non-matching; avoid using aggregate metrics as an A/B result")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("tag")
    args = parser.parse_args()
    raw = args.log.read_bytes()
    fresh, trailer, _ = raw.partition(b"== END OF LOG ==")
    if not trailer:
        parser.error("no end marker; cannot separate the current run from old logdump data")
    text = re.sub(rb"[^ -~]+", b"\n", fresh).decode("ascii")
    markers = len(re.findall(rf"\bodinrun={re.escape(args.tag)}\b", text))
    if not markers:
        parser.error(f"no {args.tag} marker in the current log")
    print(f"{args.tag}: {len(fresh)} current bytes, {markers} run markers")
    for marker in ("an OpenGL ES", "the kernel has not come back", "THE KERNEL HUNG", "END OF LOG",
                   "CpuExceptionHandlerLib", "the core has done", "the core has stopped"):
        lines = [line for line in text.splitlines() if marker in line]
        if lines:
            print(f"{len(lines)} occurrences, last: {lines[-1]}")
    stats = re.findall(r"hakios-gl: after \d+ frames: .*?; \d+ errors\b", text)
    if stats:
        print(f"Last GL error summary: {stats[-1]}")
    frames = [tuple(map(int, row)) for row in re.findall(
        r"hakios-gl: frame (\d+): .*?; (\d+) textures refilled .*?; (\d+) us "
        r"\((\d+) handing on, (\d+) waiting, (\d+) copying out\), (\d+) before it", text)]
    if frames:
        print(f"Sampled {len(frames)} frames through {max(f[0] for f in frames)}")
    steady = [f[3] for f in frames if f[0] >= 100 and f[1] == 0]
    if steady:
        print(f"No-upload glFlush sample ({len(steady)} frames, us): {summarize(steady)}")
        for cutoff in (16667, 50000, 100000, 500000):
            count = sum(value >= cutoff for value in steady)
            print(f"  >= {cutoff / 1000:g} ms: {count}/{len(steady)} ({count / len(steady):.1%})")
    print(f"launchd messages: {text.count('com.apple.xpc.launchd|')}")

    slow_calls = Counter(re.findall(r"tl: slow (\S+) \d+ at \d+, frame \d+", text))
    if slow_calls:
        print(f"EAGL slow call counts: {dict(slow_calls.most_common(10))}")
    for category, label in ((r"\[TouchEvents\] contact \d+ presence: touching", "backboardd touch activity"),
                            (r"(?:gpu: .* no answer|submit failed|GPU fault)", "GPU failure markers")):
        print(f"{label}: {len(re.findall(category, text, flags=re.I))}")

    if args.tag in ("rescue43", "rescue44", "rescue45", "rescue46"):
        replay_performance(text)

    flushes = [(int(frame), int(at), int(wall), None if cpu == 'unavailable' else int(cpu))
               for frame, at, wall, cpu in re.findall(
                   r"hakios-flush: frame (\d+) at (\d+), wall (\d+) us, thread CPU (\d+|unavailable)", text)]
    print(f"Recorded slow glFlush calls: {len(flushes)} (pre-filter)")
    if not flushes:
        return
    for title, calls in (("All", flushes), ("Frames >= 100", [f for f in flushes if f[0] >= 100])):
        if not calls:
            continue
        print(f"{title}: {len(calls)} calls, wall (us): {summarize([f[2] for f in calls])}")
        measured = [(wall, cpu) for _, _, wall, cpu in calls if cpu is not None and cpu <= wall + 500]
        rejected = Counter('unavailable' if cpu is None else 'CPU > wall + 500 us'
                           for _, _, wall, cpu in calls if cpu is None or cpu > wall + 500)
        if rejected:
            print(f"  Excluded: {dict(rejected)}")
        if measured:
            print(f"  Thread CPU (us): {summarize([cpu for _, cpu in measured])}")
            print(f"  Not on drawing thread (us): {summarize([max(0, wall - cpu) for wall, cpu in measured])}")
            print(f"  Median CPU/wall ratio: {median(cpu / wall for wall, cpu in measured):.1%}")
            print(f"  CPU >= 80% wall: {sum(cpu >= .8 * wall for wall, cpu in measured)}/{len(measured)}")
            print(f"  CPU <= 20% wall: {sum(cpu <= .2 * wall for wall, cpu in measured)}/{len(measured)}")
    methods = [(int(sel, 16), int(at), int(wall), int(result, 16)) for sel, at, wall, result in re.findall(
        r"gpu-method: selector (0x[0-9a-f]+) at (\d+) wall (\d+) us, result (0x[0-9a-f]+|0)", text)]
    phases = [tuple(map(int, row)) for row in re.findall(
        r"gpu-phase: fence (\d+) at (\d+) wall (\d+) us, copyin (\d+), lock (\d+), "
        r"prepare (\d+), ring (\d+), finish (\d+)", text)]
    names = ("copyin", "lock", "prepare", "ring", "finish")
    if methods or phases or 'gpu_slow=' in text:
        print(f"Kernel calls above threshold: {dict(Counter(hex(m[0]) for m in methods))}")
        print(f"Slow submit phases: {dict(Counter(names[max(range(5), key=lambda i: p[3 + i])] for p in phases))}")
    if methods:
        # A completion falling inside a flush can belong to a different thread.
        # Report overlap as evidence for comparison, not as a thread attribution.
        for threshold in (100_000, 500_000):
            stalls = [(at - wall, at) for frame, at, wall, _ in flushes
                      if frame >= 100 and wall >= threshold]
            overlapping = sum(any(start < end and end - wall < stop
                                  for _, end, wall, _ in methods) for start, stop in stalls)
            print(f"Steady flushes >= {threshold / 1000:g} ms with an overlapping slow GPU request: "
                  f"{overlapping}/{len(stalls)}")
    load_samples = [(int(at), {int(core): int(pct) for core, pct in re.findall(r"(\d+):(\d+)", loads)})
                    for at, loads in re.findall(r"tl: u at (\d+)((?: \d+:\d+)+)", text)]
    print(f"CPU load samples: {len(load_samples)}")
    for frame, at, wall, cpu in sorted(flushes, key=lambda f: f[2], reverse=True)[:5]:
        print(f"  Frame {frame}, t={at} us: {wall} us wall, {cpu} us CPU")
        for (start, _), (end, loads) in zip(load_samples, load_samples[1:]):
            if start < at and at - wall < end:
                print(f"    CPU load window {start}..{end} us (% busy): {loads}")
        for sel, end, duration, result in methods:
            if at - wall < end and end - duration < at:
                print(f"    GPU selector {sel:#x} ended at {end} us: {duration} us, result {result:#x}")
        for fence, end, duration, *stage_times in phases:
            if at - wall <= end <= at:
                print(f"    Fence {fence}: {duration} us, {dict(zip(names, stage_times))}")


if __name__ == "__main__":
    main()