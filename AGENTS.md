# Working Instructions

## Read first

Before making changes, read `PROJECT_CONTEXT.md` and inspect the current Git status. Treat the Yahboom factory firmware as a known-good baseline and do not modify its preserved copy.

## Repository boundaries

- Keep large vendor videos, PDFs, archives, installers, and datasheets out of Git.
- Put an untouched, minimal factory source snapshot in `firmware/yahboom_original/` only after its provenance is clear.
- Put the Linux/GCC port in `firmware/gcc_port/` rather than editing the original snapshot.
- Put host-side scripts in `tools/`, simulation code in `simulation/`, training code in `training/`, and project notes in `docs/`.
- Store generated build trees, logs, checkpoints, datasets, and local virtual environments outside Git unless a small artifact is deliberately selected for reproducibility.

## Required workflow

1. Inspect before changing.
2. Make the smallest scoped change.
3. Build and record the exact command.
4. For firmware changes, inspect the diff and binary size.
5. Do not flash or run motors without explicit user authorization for that step.
6. When hardware feedback is required, state exactly what the user should physically observe or do.
7. Commit coherent checkpoints; do not mix vendor import, build-system conversion, and controller behavior changes in one commit.

## Control-system invariants

- Determine the real control period before interpreting or copying PID gains.
- Preserve sign conventions for angle, gyro, encoders, PWM, and motor direction.
- Trace saturation, dead zone, filtering, anti-windup, and fall protection before altering gains.
- Separate measured facts from hypotheses about whether Yahboom uses strict cascade control or additive controller composition.
- Classical control is the baseline for RL; do not remove the recoverable baseline.

## Security

- Never commit secrets or credentials.
- Use SSH keys through the host SSH configuration; do not copy private keys into this repository.
- Prefer GitHub authentication through an existing credential helper or SSH agent.

