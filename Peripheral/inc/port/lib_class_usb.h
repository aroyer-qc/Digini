//-------------------------------------------------------------------------------------------------
//
//  File : lib_class_usb.h
//
//-------------------------------------------------------------------------------------------------
//
// Copyright(c) 2020 Alain Royer.
// Email: aroyer.qc@gmail.com
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software
// and associated documentation files (the "Software"), to deal in the Software without
// restriction, including without limitation the rights to use, copy, modify, merge, publish,
// distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the
// Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or
// substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
// INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE
// AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
// DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
//-------------------------------------------------------------------------------------------------

#if (USE_USB_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------

#if defined STM32F1xx
 //#include "./Peripheral/inc/port/STM32F1xx/lib_class_STM32F1_usb.h"
#elif defined STM32F4xx
 #if (USE_USB_DEVICE_DRIVER == DEF_ENABLED)
  #include "./Peripheral/inc/port/STM32F4xx/lib_class_STM32F4_usb_backend.h"
 #else
  #include "./Peripheral/inc/port/STM32F4xx/lib_class_STM32F4_usb.h"
 #endif
#elif defined STM32L4xx
 #include "./Peripheral/inc/port/STM32L4xx/lib_class_STM32L4_usb.h"
 #include "./Peripheral/inc/port/STM32L4xx/lib_class_STM32L4_usb_backend.h"
#elif defined STM32F7xx
 #include "./Peripheral/inc/port/interface/lib_class_usb_device.h"
#elif defined STM32H7xx
 #include "./Peripheral/inc/port/interface/lib_class_usb_device.h"
#endif

//-------------------------------------------------------------------------------------------------

#endif // (USE_USB_DRIVER == DEF_ENABLED)

//-------------------------------------------------------------------------------------------------
