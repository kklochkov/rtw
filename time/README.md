# Logical time

Status: **Design draft**.

This document describes the intended semantics for logical time.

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

## Representation and errors

Time values are exact rational seconds backed by `Rational64`. The backing
type is an implementation detail. A time value is representable when its
reduced numerator and positive denominator both fit in signed 64-bit integers.

Checked arithmetic reports an explicit, recoverable error if the reduced
result of a valid operation is out of range. This behavior applies in every
contract mode. Contracts diagnose precondition violations, such as a
nonpositive period; they do not propagate arithmetic failures. Correctness
does not depend on a contract check running or terminating execution.

## Periodic deadlines

Compute each deadline as `origin + index * period` using checked arithmetic.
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

The checked API signatures, clock initialization and advancement API, and
rounding rules for negative values remain open.
