# embr::ux core

* c++17 onwards

core is the foundational layer of embr::ux. It provides:

* **Scheduler** — top-down opportunistic, alarm, and periodic scheduling with pollers and FreeRTOS / ESP-IDF task-notification contexts.
* **Animator** — time-based curves and easing.
* **Sequencer** — lightweight event queuing and sequencing.
* **Bit manipulation** — sub-byte bit cursors and word-accelerated pattern fills.
* **Math & text** — small fixed-size 1D/2D matrices, vectors, affine transforms, and UTF-8 decoding.
