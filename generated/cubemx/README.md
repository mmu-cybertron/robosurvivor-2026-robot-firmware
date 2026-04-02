# CubeMX Area

This directory is reserved for files owned by `STM32CubeMX` and board-specific
startup/linker assets.

The initial repository bootstrap includes a committed `.ioc` file plus a minimal
startup/linker layout for `NUCLEO-G431RB` so CI can produce a firmware image.
When CubeMX is available, regenerate this board directory rather than editing the
generated files by hand.
