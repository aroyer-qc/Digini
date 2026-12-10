# Digini
GUI and low level library C++

## USB middleware licensing exception

The Digini USB device classes retain their existing class APIs and protocol
implementations. Their shared base and optional HID, MSC and DFU adaptations in
[usb/inc](usb/inc) and [usb/src](usb/src) are derived from STMicroelectronics
STM32 USB Device middleware v2.11.6. They retain ST copyright and are covered
by [SLA0044 Rev6](usb/LICENSE_ST_USB.md), **not MIT**. Their use and execution
are restricted to STMicroelectronics processing units as specified in that
license. CDC also uses this shared base, so the same dependency conditions
apply to CDC-only builds. The original CDC files keep their notices.

The device protocol core is the official ST middleware, currently v2.11.7;
Digini adapts it to the STM32L4 PMA controller and routes its class callbacks
to the Digini classes. The firmware project must include the middleware's
`Core` sources. This exception does not relicense the rest of Digini.

## Common USB contract

Include [lib_class_usb.h](Peripheral/inc/port/lib_class_usb.h), not a family
header. Controller states, callbacks, endpoint types and structures, and MSC
host statuses are defined once in
[lib_class_usb_def.h](Peripheral/inc/port/lib_class_usb_def.h).
`USB_State_e` describes controller state; MSC presence/readiness uses
`USB_MSC_HostStatus_e`, not a different family definition of `USB_State_e`.

Device classes use the same `USB_DeviceDriver` / `USB_DeviceBackend` interfaces
on every implemented port. `USB_Backend` is the default backend, including
non-CDC builds; it replaces `USB_DeviceBackendF4` and `USB_DeviceBackendL4`.
The optional default `myUSB_CDC` is also declared and instantiated centrally.
Other classes receive `USB_Backend` in their constructor along with their
identity and application interfaces. Backend capabilities expose the endpoint
count and isochronous support; unavailable endpoints or transfer types are
rejected before middleware endpoint bookkeeping is modified.

| Device controller | Endpoints per direction | Optional controller features |
| --- | --- | --- |
| STM32L4 FS/PMA | 8 | LPM, BCD, double buffering, isochronous transfers, selected in `usb_cfg.h` |
| STM32F4 OTG FS, internal PHY | 4 | No LPM, BCD, PMA double buffering or isochronous implementation |
| STM32F7 OTG FS / HS controller, embedded FS PHY | 6 / 8 | Same OTG limitations; one shared F7/H7 HAL backend |
| STM32H7 OTG FS / HS controller, embedded FS PHY | 8 | Same OTG limitations; one shared F7/H7 HAL backend |

The L4 PMA controller retains its callback-based implementation. PMA allocation
and OTG FIFO/register handling remain private to their respective ports; USB
classes must not depend on either memory layout. L4 parts with OTG rather than
the FS/PMA controller are not supported by this port.

Compile `Peripheral/src/port/interface/lib_class_usb_device.cpp`, the selected
family backend, `usb/src/lib_usb_device_glue.cpp`, the selected class sources,
and ST's device `Core` sources. L4 additionally needs
`Peripheral/src/port/STM32L4xx/lib_class_STM32L4_usb.cpp`. Device middleware
configuration is shared in `usb/inc/usbd_conf.h`; the family `usbd_conf.h`
headers forward to it. Do not compile a second family-specific device bridge.

F7/H7 compile
`Peripheral/src/port/interface/lib_class_usb_otg_backend.cpp` instead of a
family backend. Add the Cube HAL `pcd`, `pcd_ex`, and `ll_usb` sources and their
HAL/CMSIS include directories. Supply the board's HAL configuration with
`HAL_PCD_MODULE_ENABLED`, and a working HAL time base (`HAL_GetTick`/`HAL_Delay`).
Implement `HAL_PCD_MspInit` / `HAL_PCD_MspDeInit` for the board's 48 MHz USB
kernel clock, peripheral clock/reset, GPIO alternate functions and power supply.
On H7 this includes the VDD33USB supply/detector and, only if required by the
board wiring, its internal USB regulator. Digini does not assume a supply scheme.
The backend owns the selected OTG IRQ; do not compile a Cube-generated USB
IRQ handler or `usbd_conf.c` alongside it.

Select exactly one of `USE_USB_OTG_FS_CODE` and `USE_USB_OTG_HS_CODE`.
These flags select the **controller**, not the signaling speed: both F7/H7
selections currently use the embedded **Full Speed** PHY, 64-byte packets,
and no DMA. External ULPI/High Speed signaling is not implemented. H735/H7B3
have no separate FS controller and must select their HS controller. No M7
cache maintenance is needed for these non-DMA transfers; receive and transmit
storage remains owned by the backend until completion.

Host MSC uses one `CUSB` declaration and implementation in
`Peripheral/inc/port/interface/lib_class_usb_host.h` and
`Peripheral/src/port/interface/lib_class_usb_host.cpp`, through
`USB_HostInterface`. Replace the old per-family `lib_class_*_usb.cpp` project
entries with this common source. F4/F7/H7 now share the modern ST USB Host
middleware (`Core` and `Class/MSC` sources), HAL `hcd`/`ll_usb`, and
`usb/inc/usbh_conf.h`. The duplicated F4/F7 host configuration/bridge files
have been removed. Enable `HAL_HCD_MODULE_ENABLED`, implement the board's
`HAL_HCD_MspInit` / `HAL_HCD_MspDeInit` and HAL time base as above, and do not
compile another host bridge or OTG IRQ handler.

Before calling `USB.Initialize()`, register
`USB.SetVBUSCallback(BoardUSBPower)`, where the board function has signature
`SystemState_e BoardUSBPower(bool Enable)` and returns `SYS_READY` on success.
It must operate the actual VBUS switch/supply; no empty successful default is
provided. Check the `SystemState_e` result from `Initialize()` and
`DeInitialize()`, and poll `Process()` in the host task. Failures are exposed
as `USB_MSC_HOST_ERROR`, including HAL errors that ST's core otherwise ignores.
`USB_HOST_IRQ_PRIO` defaults to 5; device IRQ priority remains
`USB_DEVICE_IRQ_PRIO`. Host transfers use the embedded PHY in Full Speed
mode, real IN/OUT data toggles and no DMA. Only one host instance can own the
controller at a time.

FatFs USB storage uses the common `FatFS_USB_Key` backend directly with
`USB.GetUSBH_Handle()`. The external `TaskUSB_Host` singleton and obsolete
F4/F7/H7 `CFatFS_CUSB` backends are no longer used. Read-only builds retain
the disk interface and return `RES_WRPRT` for writes.

The unused, incomplete F7/H7 Host/Device stack drafts and duplicated legacy
family headers have been removed. This does not add device ports for
F1/LPC or host support to the L4 PMA controller: unsupported selections
now fail explicitly at configuration time. Select exactly one USB role.

Run `.\Tests\USB\run.ps1` from the Digini directory with `arm-none-eabi-gcc`, `arm-none-eabi-g++` and
`g++` available. In the AntiqueRadio layout, the tests use the sibling nOS and
ST device middleware dependencies and the application nOS configuration.
The expanded matrix also uses the locally installed Cube packages under
`%USERPROFILE%\STM32Cube\Repository`: F4 v1.28.3, F7 v1.17.4 and H7 v1.12.1.
It syntax-checks the six device class profiles on F407/L432/F767/H743/H735/H7B3,
including FS and HS controller selections where available, L4 optional
features, and rejected configurations. It compiles against the real ST Host
middleware and PCD/HCD/LL sources, and runs native Host/FatFs lifecycle,
OTG callback/buffer-ownership and Device endpoint-capability regressions with
mock controllers/middleware.
They do not validate electrical USB behavior or replace on-board testing.

![alt text](https://github.com/aroyer-qc/Digini/blob/master/Digini.png)

# Digini

Digini is a HAL and GUI library written in embedded C++. It is highly optimized and is also a highly configurable graphic library. GUI is based on Widget/Service concept. What this mean is, your application is running on his own task loop, and is not aware the GUI even exist. the GUI on its side is running multiple task to display graphic page. Those page are a chain list of widget, and those widget are configured with information about position, graphic to use, service to call to display the proper information and link to other page. all information is processed via variables and/or call to users functions.

  ## Note(s):
  
>   * Widget are easy to add in Digini.
    
  ## Feature:

>   * Code is C++ (following embedded rules found on IAR C++ document [Inefficiencies of C++: Fact or Fiction?](https://github.com/aroyer-qc/Digini/blob/master/inefficiencies%20of%20c++fact%20or%20fiction.pdf)).
>   * Run on nOS from Jim Tremblay. See [RTOS for microcontrollers](https://github.com/jimtremblay/nOS)
>   * Digini graphics run parallel and independant of the main application, all graphics are handles via service.
>   * Data are display by hooking to variables and/or by calling function(s), input are also done via variables and/or function(s). no graphic code exist in application.
>   * Control over the application can be done via state machine and/or message at the discretion of the application user.
>   * Skin data is loaded from SD card via a skin file (.skn). to build a skin file you can used my application [SkinGUI_Builder](https://github.com/aroyer-qc/SkinGUI_Builder)
  
  ## Widget list so far:
  
>    * Background widget to display background layer.
>    * Basic box.
>    * Basic button with text (no graphic).
>    * Basic rectangle.
>    * Button with text, icon and support for multiple graphic so button can have different state. ( EX. normal, pressed, gray out)
>    * Exchange is a non grahical special widget to exchange data between graphic page.
>    * Gif to display gif as animation.
>    * Graph display XY plot live or static (WIP).
>    * Icon support for multiple graphic to display different state.
>    * Label to display static/formatted label. also support for different language.
>    * Label list, like label but with a list different label according to state.
>    * Meter, (WIP).
>    * Panel, can add touch zone with graphics under other widget.
>    * Progress bar.
>    * Spectrum analyser display (Use data from application, no processing).
>    * Terminal basic terminal screen.
>    * Virtual is a non grahical special widget to decide whart page to display according to application setting.
>    * Virtual windows (WIP).
  
  ## Standard service provided in library
  
>    * SERV_ID_BACK    Service to copy background to background layer.
>    * SERV_ID_BDEF    Service to handle button used only to jump to other page link. Ex. Setting, Back, Ok, etc...
>    * SERV_ID_DATE    Service to return the date of the system into a formatted string.
>    * SERV_ID_DAYS    Service to return the days of the system into a formatted string.
>    * SERV_ID_INPT    Service to input data via a generic page in decimal or hexa.
>    * SERV_ID_INPS    Service to input string via a generic page. (WIP).
>    * SERV_ID_NONE    Service to return default state
>    * SERV_ID_RFSH    Service to display static widget
>    * SERV_ID_SKLD    Service to return percentage of the skin loading progression
>    * SERV_ID_TIME    Service to return the timeof the system into a formatted string (can handle all format defined by user).
>    * SERV_ID_XCHG    Service to exchange data via structure between page. (title, min, max, value, edit type)
