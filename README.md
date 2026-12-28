# embr::ux core

* c++17 onwards
* heap-free

core is the foundational layer of embr::ux. It provides:

* **Scheduler** — top-down opportunistic, alarm, and periodic task coordination with pollers and FreeRTOS / ESP-IDF task-notification contexts.
* **Animator** — time-based curves and easing.
* **Sequencer** — time-ordered priority queue for deferred callbacks.
* **Bit manipulation** — sub-byte cursors and word-accelerated pattern fills.
* **Math & text** — small fixed-size 1D/2D matrices, vectors, affine transforms, and UTF-8 decoding.
