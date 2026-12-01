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

## USB family port layout

Each family has its middleware configuration and low-level bridge in
`usb/<family>/`:

| Family | Role | Configuration | Low-level implementation |
| --- | --- | --- | --- |
| STM32F4 | Host | `usb/STM32F4/usbh_conf.h` | `usb/STM32F4/usbh_conf.c` |
| STM32F7 | Host | `usb/STM32F7/usbh_conf.h` | `usb/STM32F7/usbh_conf.c` |
| STM32L4 | Device | `usb/STM32L4/usbd_conf.h` | `usb/STM32L4/usbd_conf.cpp` |

Use `usbh_conf` for Host and `usbd_conf` for Device on every family. Compile
the matching implementation and add its family directory to the include
paths. C bridges use `.c`; bridges calling Digini C++ classes use `.cpp`,
with C linkage for the ST entry points. Do not put these entry points in
the peripheral class implementations.

ST's LL prototypes remain in its `usbh_core.h` / `usbd_core.h`; family-specific
support declarations belong in the matching configuration header.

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
