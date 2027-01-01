# Credits

**Makohai** is by delirioux and Claude: generative tracker grooves for the FM-1. Each work below keeps its own licence
(see [LICENSE](LICENSE), [LICENSING.md](LICENSING.md) and [LICENSES/](LICENSES/)).

- **[Dinghy](https://github.com/zvenson/dinghy)** by [zvenson](https://github.com/zvenson) (GPL-3.0): what Makohai is built on: the wiring, the host
  mode, the platform's docs
- **[Felucca](https://github.com/hugelton/Felucca)** by Leo Kuroshita ([@kurogedelic](https://github.com/kurogedelic), [Hügelton Instruments](https://hugelton.com),
  GPL-3.0-only): the platform: the hardware layer, USB, the update and the rescue, the drawing, the build tools, the
  installer and its package format
- **[SLOOP](https://github.com/isod89/sloop-fm1)** by [isod89](https://github.com/isod89) (GPL-3.0): the platform as Dinghy carries it, with SLOOP's changes
- Update loader's screen and lights (`firmware/loader/ldr_screen.c`, `ldr_leds.c`, `fm1_lcd_init.h`): from [felucca-bsp](https://github.com/hugelton/felucca-bsp)
  ([MPL-2.0](LICENSES/MPL-2.0-felucca-bsp.txt)). The screen and its bar by [Charles Vestal](https://github.com/charlesvestal); the percentage,
  USB LOST, DONE and the moving piece while it waits by [Henri David](https://github.com/hdavid); the keys that fill with the bar by
  [KarolGralewski](https://github.com/KarolGralewski); the panel's setup by Drew Robinson
- The screen on newer FM-1s (`firmware/src/lcd.c`): the panel's whole setup, found by Jake Handy; here as
  [Felucca](https://github.com/hugelton/Felucca) 1.8.4 has it, by Leo Kuroshita and [foomatic](https://github.com/foomatic)
- Browser version: Felucca's page, after [X0X](https://github.com/charlesvestal/fm1-x0x) by [Charles Vestal](https://github.com/charlesvestal) (GPL-3.0)
- Fonts: Terminus by Dimitar Zhekov ([SIL OFL 1.1](assets/fonts/Terminus-LICENSE.txt)), all of the screen's text; the browser page's labels:
  [DotGothic16](https://github.com/fontworks-fonts/DotGothic16) by The DotGothic16 Project Authors ([SIL OFL 1.1](web/emu/fonts/OFL.txt))
- Package format and boot files: [JieLi AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) ([Apache-2.0](LICENSES/Apache-2.0.txt))
