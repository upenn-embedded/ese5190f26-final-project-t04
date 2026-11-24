# ThermoPal review materials

- [Final project proposal](../README.md#final-project-proposal) — system diagram, HRS, SRS and the project BOM.
- [Sprint Review #1](../README.md#sprint-review-1) — display behavior, button timing and the [LCD demo](../videos/sprint-1/lcd-demo.mp4).
- [Sprint Review #2](../README.md#sprint-review-2) — NTC readings, firmware updates and the next lab tasks.
  - [Power and protection bench results](sprint-2-power-and-protection-evidence.md) — relay schematic, original photos, measurements and the [fan trial video](../images/sprint-2/power-and-protection/12-fan-spin-up-bench-trial.mp4).
  - [Board smoke test](../tests/board_smoke/README.md) — a standalone procedure for checking the two NTC channels.
- [MVP Demo](../README.md#mvp-demo) — [bench wiring and results](mvp-bench-integration.md) with separate videos for the [20 °C setpoint cutoff](../videos/mvp/cooling-and-cutoff.mp4) and [low-temperature shutdown](../videos/mvp/low-temperature-shutdown.mp4).
- [Firmware entry point](../main.c) — project source. The standalone test programs each have their own entry point.

## Where to add new work

- **Reports and test notes.** Add each milestone section to the root README. Put detailed test procedures and results in a short English page under `docs/` and link it here when it is ready.
- **Photos, schematics and logs.** Add assets under the corresponding milestone in `images/` or a milestone-specific evidence folder. Use descriptive names such as `relay-cutoff-scope.png` and link each item from the test it supports. Preserve paths already cited in a report.
- **Video.** Put new clips under `videos/<milestone>/`, such as `videos/mvp/`. Keep published clips at their existing URLs.
- **Standalone tests.** Use a named folder under `tests/` with the test program and an English README. Keep application firmware at the root with its current build layout.
- **Submission links.** Use full GitHub URLs for clickable links in the root README. After exporting the report, open an evidence link and a video link from the PDF to check that both lead to GitHub.
