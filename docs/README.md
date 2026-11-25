# ThermoPal review materials

- [Final project proposal](../README.md#final-project-proposal) — system diagram, HRS, SRS and the project BOM.
- [Sprint Review #1](../README.md#sprint-review-1) — display behavior, button timing and the [LCD demo](../videos/sprint-1/lcd-demo.mp4).
- [Sprint Review #2](../README.md#sprint-review-2) — NTC readings, firmware updates and the next lab tasks.
  - [Power and protection bench results](sprint-2-power-and-protection-evidence.md) — relay schematic, original photos, measurements and the [fan trial video](../images/sprint-2/power-and-protection/12-fan-spin-up-bench-trial.mp4).
  - [Board smoke test](../tests/board_smoke/README.md) — a standalone procedure for checking the two NTC channels.
- [MVP Demo](../README.md#mvp-demo) — [bench wiring and results](mvp-bench-integration.md) with separate videos for the [20 °C setpoint cutoff](../videos/mvp/cooling-and-cutoff.mp4) and [low-temperature shutdown](../videos/mvp/low-temperature-shutdown.mp4).
- [Integrated MVP firmware](../thermopal_three_button/README.md) — build profiles, active pin map and [application entry point](../thermopal_three_button/main.c). Earlier subsystem tests are linked from their sprint sections.

## Sprint 2 UART captures

[Startup](../images/sprint-2/f73bb9da270d9313a07c41b33f6cbc36.png) · [FIN warming](../images/sprint-2/231865377decaf727a4d8225b1023ff7.png) · [FIN peak](../images/sprint-2/31a9897f8ccf2d3fa465b165be8953c0.png) · [PLATE warming](../images/sprint-2/6fbb1b29763794f99c21bee7960ee6f9.png)

## Where to add new work

- **Reports and test notes.** Add each milestone section to the root README. Put detailed test procedures and results in a short English page under `docs/` and link it here when it is ready.
- **Photos, schematics and logs.** Add assets under the corresponding milestone in `images/` or a milestone-specific evidence folder. Use descriptive names such as `relay-cutoff-scope.png` and link each item from the test it supports. Preserve paths already cited in a report.
- **Video.** Put new clips under `videos/<milestone>/`, such as `videos/mvp/`. Keep published clips at their existing URLs.
- **Standalone tests.** Use a named folder under `tests/` with the test program and an English README. Keep application firmware at the root with its current build layout.
- **Submission links.** Use full GitHub URLs for clickable links in the root README. After exporting the report, open an evidence link and a video link from the PDF to check that both lead to GitHub.
