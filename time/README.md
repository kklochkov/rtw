# Logical time

The exact value types and checked arithmetic are available in
`time/logical_time.h` (Bazel target `//time`, namespace `rtw::time`).
The logical clock and timer conversion are still design work.

Logical time is the timeline used to order simulation and other deterministic
work. It is distinct from wall-clock time, which an application may use to pace
execution. Advancing or pausing wall-clock pacing does not change the meaning
of a logical deadline.

## Concepts

- **`TimePoint`**: an instant on a logical timeline.
- **`Duration`**: a signed interval. Subtracting two points on the same timeline
  yields a duration; adding a duration to a point yields another point.
- **`Period`**: a strictly positive interval between successive deadlines in a
  periodic schedule. Timing calculations use periods, with explicit conversion
  to `Duration` for arithmetic.
- **`Frequency`**: a strictly positive rational rate in hertz. Convert it
  explicitly to a `Period`: `60000/1001 Hz` gives exactly `1001/60000 s`.
- **Clock**: the authority that reports the current logical time for an
  execution domain. A clock advances monotonically; it may remain at the same
  instant while multiple activations execute.

## Value API

| Expression | Result |
|---|---|
| `Duration::from_seconds(numerator, denominator = 1)` | A checked signed duration in exact seconds |
| `TimePoint{}` / `TimePoint{offset}` | The timeline's epoch / a point at a signed offset from it |
| `Period::from_duration(duration)` | A checked positive period |
| `Frequency::from_hertz(numerator, denominator = 1)` | A checked positive frequency in exact hertz |
| `frequency.period()` / `period.duration()` | The exact reciprocal period / the period as a duration |
| `point + duration` / `later - earlier` | A checked time point / a checked signed duration |
| `period * index` | A checked duration; the index is a nonnegative `std::int64_t` |

`Duration{}` is zero. Fraction factories take signed 64-bit integers and
require a positive denominator. The caller must only compare or subtract
points from the same timeline; points do not carry a timeline ID.

## Representation and errors

Time values are exact rational seconds backed by `Rational64`. The backing
type is an implementation detail. A time value is representable when its
reduced numerator and positive denominator both fit in signed 64-bit integers.

Checked operations return `stl::Expected<T, TimeError>`. If the reduced result
of a valid operation is out of range, the error is `TimeError::OVERFLOW` in
every contract mode. Contracts diagnose precondition violations, such as a
nonpositive period. If the contract mode lets execution continue, invalid input
returns `TimeError::INVALID_INPUT`.

## Periodic deadlines

Compute each deadline in two checked steps: `period * index`, then
`origin + offset`. To carry the first error through the calculation, use
`and_then`:

```cpp
const auto deadline = (period * index).and_then(
    [origin](rtw::time::Duration offset) noexcept { return origin + offset; });
```

For a period of `1/240 s`, index 240 is exactly one second after the origin.
There is no cumulative drift from rounding each period. The scheduler owns
the activation index and decides whether the first activation is due at the
origin or one period later.

## Deadline ordering and rounding

Logical deadlines are compared before any conversion to a coarser clock,
timer, or display unit. Rounding a deadline for such a conversion must not
change its logical ordering. Two deadlines are simultaneous only when they are
equal in logical time.

For example, deadlines at 10.1 ns and 10.8 ns remain ordered even if both round
up to an 11 ns wake-up. The time library must preserve enough information to
compare the logical deadlines; the scheduler is responsible for deciding how
to dispatch work that is ready at a wake-up.

This distinction separates **when work is logically due** from **when an
executor wakes up**. It does not prescribe a scheduler policy such as FIFO,
priority, or fair scheduling.

## Physics boundaries

A fixed-step physics boundary at time `t` is the start of the interval
`[t, t + step)`. The state at `t` and inputs admitted for that boundary
determine the step to `t + step`. The execution design must define an input
cutoff for each boundary; time types alone do not decide whether a command is
visible to a step.

## Scope

This library defines logical-time values and arithmetic. It does not own
component scheduling, executor dispatch, wall-clock pacing, or physics
integration.

Clock initialization and advancement, and timer rounding for negative values,
remain open.
