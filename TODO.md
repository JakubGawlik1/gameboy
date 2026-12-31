# TODO

- [ ] Ignorować zapisy do `0xA000–0xBFFF` dla kartridży bez RAM. Sprawdzić test `bus.no_eram`.
- [ ] Na STM32 porównać czas jednego `cpu_bus_read()` (w cyklach procesora) przy jednym i trzech wywołaniach `get_memory_sector()` dla tego samego adresu. Sprawdzić, czy dodatkowy koszt pozwala utrzymać emulację w czasie rzeczywistym przy włączonych optymalizacjach kompilatora.
