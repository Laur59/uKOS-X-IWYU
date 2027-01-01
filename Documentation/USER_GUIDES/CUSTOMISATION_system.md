# System customisation

The system offers extensive customization capabilities to achieve the desired behaviour, with fine-tuning accomplished by strategically modifying the behavioural descriptions within CMakeLists.txt.

### Adding console tools or processes

```cmake
# Example: adding the man tool to the CLI library
target_sources(tool_u PRIVATE
    ${PATH_OSYS}/CLI/man/man.c
)

# Example: adding the process alive
target_sources(proc_u PRIVATE
    ${PATH_OSYS}/Processes/alive/alive.c
    ${PATH_BASE}/Processes/alive/stub_alive.c
)
```

### Adding managers

```cmake
# Example: adding the urt0 manager
add_source_with_define(libx_p ${PATH_OSYS}/Lib_serials/urt0/urt0.c CONFIG_MAN_URT0_S)
```

### Adding third party MicroPython library

```cmake
# Example: adding the MicroPython tool
target_sources(tool_u PRIVATE
    ${PATH_OSYS}/CLI/microPython/microPython.c
)
...
# All library components
set(UKOS_COMPONENTS rtcb_p kern_p kern_u libx_p libx_u proc_p proc_u tool_u ${TINYUSB})

# Optional manager
add_MicroPython()
target_link_libraries(tool_u PRIVATE $<COMPILE_ONLY:MicroPython::MicroPython>)
```

`add_MicroPython()`, `add_EigenMath()` and `add_FatFs()` link the archive and define an
imported target (`MicroPython::MicroPython`, `EigenMath::EigenMath`, `FatFs::FatFs`) that
carries the include path of the library. The last line gives that path to `tool_u`, the
component whose source includes `microPython.h`. `COMPILE_ONLY` takes the include path only:
the archive is already linked through `UKOS_COMPONENTS`.

### Adding third party TinyUSB library

```cmake
# TinyUSB integration (must be before library definitions)
add_TinyUSB(
    SPEED FS
    PROFILE cdc_cdc
)
...
# With the TinyUSB process
target_sources(proc_u PRIVATE
    ${PATH_OSYS}/Processes/TinyUSB/TinyUSB.c
    ${PATH_BASE}/Processes/TinyUSB/stub_TinyUSB.c
)
```

### Adding third party FatFs library

```cmake
# FatFs (file system) integration. One archive per core,
# Third_Parties/Library/FatFs/${CORE}/libFatFs.a, serves the three volumes
# "sdcard", "sdnand" and "flash"; each is reached through the storage manager,
# so the variant must also compile the managers of the drives it uses.
add_FatFs()
# The components that include its headers: here the "fs" command
target_link_libraries(tool_u PRIVATE $<COMPILE_ONLY:FatFs::FatFs>)
```

### Adding third party LVGL library

```cmake
# Graphic library integration. DISPLAY names the panel and selects
# Third_Parties/Library/LVGL/${DISPLAY}/${CORE}/libLVGL.a
add_LVGL(DISPLAY WKS43WV067_5_Inches)
```

That one line is all the system image needs to serve the downloadable `q_LVGL`
applications. Their drawing code and the panel headers (`lcd_display.h`, `lv_conf.h`)
are their own: they put `Library/LVGL/${DISPLAY}`, `Library/LVGL/${DISPLAY}/${CORE}`
and `Library/LVGL` on their include paths. The last one holds the public headers of
LVGL (`lvgl.h` and `include/lvgl/`), which `cmake --install` copies next to the
archives: the cloned repository `Third_Parties/LVGL/LVGL-current` is needed to build
the archives, not to use them.

A system source that draws on the display needs the same headers. `add_LVGL()` leaves
their directories in `LVGL_INCLUDE_DIRECTORIES`, to be given to the library that holds
such a source:

```cmake
add_LVGL(DISPLAY WKS43WV067_5_Inches)
target_include_directories(proc_u PRIVATE ${LVGL_INCLUDE_DIRECTORIES})
```

#### Boot banner on the display

The `splash` process (`OS/Processes/splash`) draws the banner of the system on the
display at boot, so a board whose console waits for a terminal on a USB CDC port shows
that it is ready. It turns the panel on, renders the banner once into the frame buffer,
then calls `lv_deinit()`, frees its memory and terminates: the display keeps showing the
frame buffer, and an application is free to initialise LVGL for itself afterwards.

```cmake
target_sources(proc_u PRIVATE
    ${PATH_OSYS}/Processes/splash/splash.c
    ${PATH_OSYS}/Processes/splash/splash_ui.c
    ${PATH_BASE}/Processes/splash/stub_splash.c
)
target_include_directories(proc_u PRIVATE ${PATH_OSYS}/Processes/splash)
```

The launcher starts it like any other process. The board supplies `stub_splash.c`, with
`stub_splash_on()` (panel power and display controller) and `stub_splash_flush_cb()`
(copy of the rendered area into the frame buffer); the banner is laid out for an
800 x 480 panel. `Firefly_H743`, `Discovery_N657` and `Discovery_V873` have it.

The archive has to exist for the panel *and* the variant's core:

| Panel | Cores built |
| ----- | ----------- |
| `RK050HR18_5_Inches` | `CORTEX_M55`, `CORTEX_M85` |
| `TFT_2_4_Inches` | `RV64IMAFDC` |
| `WaveShare_2_Inches` | `CORTEX_M55` |
| `WKS43WV067_5_Inches` | `CORTEX_M7` |

To add a pairing, extend `SUPPORTED_CORES` / `CORE_DISPLAY` in
`Third_Parties/LVGL/CMakeLists.txt` and create `Construction/<panel>/<core>/` with its
own `CMakeLists.txt` and `lv_conf.h`.

### Adding third party TensorFlow Lite Micro library

```cmake
# Locates Library/Tflite-micro/${CORE}/libTFLite.a, adds the TFLite-micro, flatbuffers and
# gemmlowp include directories, and defines SYSTEM_TFLITE_S
add_Tflite()
```

**No target variant currently calls this.** TFLite is used only by the downloadable
`l_MLPs` applications, which wire it themselves rather than through the macro:

```cmake
set(PATH_INCLUDES
    ${PATH_TP_LIBRARY}/Tflite-micro/Generic/CORTEX_M_generic
    ...
)
find_library(MYLIB TFLite ${PATH_TP_LIBRARY}/Tflite-micro/${CORE})
```

The macro picks the generic header tree from the architecture, not the core:
`Generic/CORTEX_M_generic` on ARM and `Generic/RISCV64_generic` on
RISC-V, the latter being ISA-independent and serving rv32 as well as rv64 despite its
name.

One thing it cannot do for you: the RV32 and RV64 archives are built release, with the
error strings stripped, so a consumer must also compile with `TF_LITE_STRIP_ERROR_STRINGS`
and `NDEBUG` or its op-resolver will reference the `MicroPrintf` that is no longer there.

Models are committed as `.xxd` hex dumps, not as `.tflite`:
`ukos_add_tflite_models(<target> <model>.xxd ...)` regenerates `<model>.c_inc` from the
dump and needs `xxd`. The application build already calls it, in
`Applications/cmake/application.cmake`.

`add_MicroPython()`, `add_FatFs()`, `add_LVGL()` and `add_Tflite()` all **append** to
`UKOS_COMPONENTS`, so they have to come after the `set(UKOS_COMPONENTS ...)` line and
before `include(system)`. `add_TinyUSB()` is the exception: it has to run before the
library definitions, because `${TINYUSB}` is also named in their
`target_link_libraries()`.

### Customising the kernel

By construction, the kernel is set with the following configuration:

| Argument          |  Description                                                    |
| ----------------- | --------------------------------------------------------------- |
| KKERN_WITH_STATISTICS_S = true | Include the statistics |
| KKERN_WITH_DEBUG_S = true | Include the stop |
| KKERN_WITH_TRTC_S = true | Support the hardware RTC              |
| KKERN_NB_PROCESSES = 48U | Max. 48 processes                |
| KKERN_NB_MAILBOXES = 48U | Max. 48 mailboxes |
| KKERN_NB_SEMAPHORES = 48U | Max. 48 semaphores       |
| KKERN_NB_MUTEXES = 48U | Max. 48 mutexes |
| KKERN_NB_SOFTWARE_TIMERS = 8U | Max. 8 software timers |
| KKERN_NB_SIGNALS = 8U | Max. 8 signals |
| KKERN_NB_POOLS = 8U | Max. 8 pool regions    |
| KKERN_NB_PRECISE_SIGNALS = 8U | Max. 8 precise signals |

Adaptation example

```cmake
# Modifying the number of objects

add_compile_definitions(
    KKERN_NB_MAILBOXES=8U
    KKERN_NB_MUTEXES=8U
    KKERN_NB_PROCESSES=8U
    KKERN_NB_SEMAPHORES=8U
    KKERN_NB_SIGNALS=2U
)
...
# Modifying the behaviour of the kernel

# Remove the statistics
add_compile_definitions(KKERN_WITH_STATISTICS_S=false)
```

### Customising the libraries

By construction, the libraries are set with the following configuration:

| Argument                  | Description                                  |
| ------------------------- | -------------------------------------------- |
| KGLOBAL_WITH_MMX1_S = false | Without the support of an external SPI FLASH |
| KGLOBAL_RND_SOFT_S = true   | With a software random generator             |

Adaptation example

```cmake
# Adding the support of the MMX
add_compile_definitions(KGLOBAL_WITH_MMX1_S=true)
```
