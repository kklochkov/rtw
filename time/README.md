# Logical time

The exact value types, checked arithmetic, and logical clock are available in
`time/logical_time.h`. Duration conversions are in `time/chrono.h`. Both
headers are provided by the Bazel target `//time` in namespace `rtw::time`.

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
- **`LogicalClock`**: the authority that reports the current logical time for an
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

`LogicalClock` starts at the epoch by default, or at an explicitly supplied
`TimePoint`. `now()` reads the current point. `advance_to(point)` accepts the
same point or a later one; it returns `false` for an earlier point and leaves
the clock unchanged. The caller drives advancement.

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

## `std::chrono` duration conversions

`from_chrono` converts integral tick counts to exact logical durations, reducing
the fraction before checking its range. `to_chrono` converts a logical duration
to a specified integral `std::chrono::duration`. Both accept signed or unsigned
tick representations up to 64 bits and return `TimeError::OVERFLOW` when the
result does not fit.

```cpp
using namespace std::chrono_literals;
const auto ticks = rtw::time::from_chrono(250ms).and_then(
    [](rtw::time::Duration duration) noexcept {
      return rtw::time::to_chrono<std::chrono::nanoseconds>(
          duration, rtw::time::Rounding::CEIL);
    });
```

`Rounding::EXACT` returns `TimeError::INEXACT` for a fractional tick.
`Rounding::CEIL` rounds toward positive infinity: `10.8 ns` becomes `11 ns`,
and `-10.8 ns` becomes `-10 ns`.

The conversions only operate on durations. Logical time points have their own
epoch; live pacing must supply its own mapping to a wall-clock origin.

### Deadline ordering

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

### Mixed-rate reference trace

Start gameplay (60 Hz), physics (240 Hz), control (100 Hz), and sensors
(30 Hz) at index zero and origin zero. The table shows selected instants
through 55 ms. For this fixture, simultaneous work runs in sensor, control,
gameplay, physics order, skipping streams that are not due.

| Exact logical time | Expected execution |
|---|---|
| `0 ms` | Sensor, control, gameplay, then physics starts. |
| `100/3 ms` | Sensor, gameplay, then physics. Their deadlines compare equal. |
| `275/6 ms` | Physics starts the interval ending at `50 ms`. |
| `47 ms` | A one-shot event runs without splitting the physics interval. |
| `50 ms` | Control publishes, gameplay runs, then physics closes its inputs and starts the next step. That step sees the control output. |
| `325/6 ms` | Physics starts again and can see commands deferred past the `50 ms` cutoff. |

| Command | Admission | First eligible physics step |
|---|---|---|
| A | `49 ms` | `50 ms` |
| B | `50 ms`, before physics closes its inputs | `50 ms` |
| C | `50 ms`, after physics closes its inputs | `325/6 ms` |
| D | `50.1 ms` | `325/6 ms` |

B and C have the same timestamp but different visibility. An executor must
preserve which side of the cutoff each was admitted on. The time-library test
checks the exact timestamps and ties; the execution order and command
visibility are expected results for an executor test.

## Scope

This library defines logical-time values and arithmetic. It does not own
component scheduling, executor dispatch, wall-clock pacing, or physics
integration.

Live pacing and floating-point `std::chrono` conversions are outside this API.
