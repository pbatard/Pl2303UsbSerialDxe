/** @file
  Header file for USB Serial Driver's Data Structures.

Copyright (c) 2026, Pete Batard <pete@akeo.ie>
Copyright (c) 2004 - 2013, Intel Corporation. All rights reserved.
Portions Copyright 2012 Ashley DeSimone
SPDX-License-Identifier: BSD-2-Clause-Patent

**/

#ifndef _PL2303_USB_SERIAL_DRIVER_H_
#define _PL2303_USB_SERIAL_DRIVER_H_

#include <Library/BaseMemoryLib.h>
#include <Library/DebugLib.h>
#include <Library/MemoryAllocationLib.h>
#include <Library/UefiBootServicesTableLib.h>
#include <Library/UefiLib.h>
#include <Library/DevicePathLib.h>

#include <Protocol/DevicePath.h>
#include <Protocol/UsbIo.h>
#include <Protocol/SerialIo.h>

//
// US English LangID
//
#define USB_US_LANG_ID  0x0409

//
// Supported Vendor Ids
//
#define VID_PROLIFIC    0x067B

//
// Supported Product Ids
//
#define DID_PL2303      0x2303

//
// USB request types
//
// bmRequestType = OUT | Vendor | Device (used for vendor write)
#define PL2303_VENDOR_WRITE_REQUEST_TYPE    0x40
// bmRequestType = IN  | Vendor | Device (used for vendor read)
#define PL2303_VENDOR_READ_REQUEST_TYPE     0xC0
// bmRequestType = OUT | Class  | Interface (used for CDC class commands)
#define PL2303_CLASS_REQUEST_TYPE           0x21

//
// Vendor request code (bRequest for both vendor read and write)
//
#define PL2303_VENDOR_REQUEST               0x01

//
// CDC class request codes
//
#define PL2303_SET_LINE_CODING              0x20
#define PL2303_GET_LINE_CODING              0x21
#define PL2303_SET_CONTROL_LINE_STATE       0x22

//
// SET_CONTROL_LINE_STATE wValue bit definitions
//
#define PL2303_CONTROL_DTR                  0x0001
#define PL2303_CONTROL_RTS                  0x0002

//
// SET_LINE_CODING CharFormat values (stop bits)
//
#define PL2303_STOP_BITS_1                  0x00
#define PL2303_STOP_BITS_15                 0x01
#define PL2303_STOP_BITS_2                  0x02

//
// SET_LINE_CODING ParityType values
//
#define PL2303_PARITY_NONE                  0x00
#define PL2303_PARITY_ODD                   0x01
#define PL2303_PARITY_EVEN                  0x02
#define PL2303_PARITY_MARK                  0x03
#define PL2303_PARITY_SPACE                 0x04

//
// PL2303 vendor register addresses (wValue for vendor read/write requests)
//
#define PL2303_REG_FLOW_CTRL                0x0000
#define PL2303_REG_MODEM_CTRL               0x0001
#define PL2303_REG_CONFIG                   0x0002

//
// PL2303_REG_FLOW_CTRL (reg 0) wIndex values for hardware flow control.
// These are OR-ed into bits [7:4] of the register.
// (See Linux pl2303.c: pl2303_update_reg(serial, 0, PL2303_FLOWCTRL_MASK, ...))
//
#define PL2303_FLOWCTRL_NONE                0x00  // No hardware flow control
#define PL2303_FLOWCTRL_RTS_CTS             0x60  // RTS/CTS hardware flow control

//
// PL2303_REG_CONFIG (reg 2) initialization value.
// Written during device startup (non-legacy HX+ devices).
// (See Linux pl2303_startup: pl2303_vendor_write(serial, 2, 0x44))
//
#define PL2303_CONFIG_INIT                  0x44

//
// Valid baud rate range for PL2303
//
#define PL2303_MIN_BAUD_RATE                75
#define PL2303_MAX_BAUD_RATE                6000000

//
// USB request timeouts (ms)
//
#define WDR_TIMEOUT                         5000  // default control transfer timeout
#define WDR_SHORT_TIMEOUT                   1000  // shorter control transfer timeout

//
// PL2303 polling timeout (ms) and FIFO depth
//
#define PL2303_TIMEOUT                      16
#define PL2303_MAX_RECEIVE_FIFO_DEPTH       256

//
// Macro used to check for USB transfer errors
//
#define USB_IS_ERROR(Result, Error)           (((Result) & (Error)) != 0)

//
// USB endpoint type mask (bits 1:0 of bmAttributes)
//
#define USB_ENDPOINT_TYPE_MASK              0x03
#define USB_ENDPOINT_BULK                   0x02

//
// USB endpoint direction bit in bEndpointAddress
//
#define USB_ENDPOINT_DIR_IN                 0x80

//
// Max software FIFO depth for buffering received data
//
#define SW_FIFO_DEPTH                       1024

//
// CDC line coding structure sent with SET_LINE_CODING (7 bytes, packed)
//
#pragma pack(1)
typedef struct {
  UINT32    DteRate;    // Baud rate in bits per second (little-endian)
  UINT8     CharFormat; // Stop bits: 0=1, 1=1.5, 2=2
  UINT8     ParityType; // Parity: 0=None, 1=Odd, 2=Even, 3=Mark, 4=Space
  UINT8     DataBits;   // Data bits: 5, 6, 7, or 8
} PL2303_LINE_CODING;
#pragma pack()

//
// Struct to define a USB device as a vendor and product ID pair
//
typedef struct {
  UINTN     VendorId;
  UINTN     DeviceId;
} USB_DEVICE;

//
// Struct to describe the control bits of the device.
// TRUE = enabled, FALSE = disabled.
//
typedef struct {
  BOOLEAN    HardwareFlowControl;
  BOOLEAN    DtrState;
  BOOLEAN    RtsState;
  BOOLEAN    HardwareLoopBack;
  BOOLEAN    SoftwareLoopBack;
} CONTROL_BITS;

//
// Struct to describe the status bits of the device.
// TRUE = enabled, FALSE = disabled.
//
typedef struct {
  BOOLEAN    CtsState;
  BOOLEAN    DsrState;
  BOOLEAN    RiState;
  BOOLEAN    SdState;
} STATUS_BITS;

//
// Structure to describe the last attributes of the USB Serial device
//
typedef struct {
  UINT64              BaudRate;
  UINT32              ReceiveFifoDepth;
  UINT32              Timeout;
  EFI_PARITY_TYPE     Parity;
  UINT8               DataBits;
  EFI_STOP_BITS_TYPE  StopBits;
} PREVIOUS_ATTRIBUTES;

//
// Structure to describe the USB Serial device instance
//
#define USB_SER_DEV_SIGNATURE  SIGNATURE_32 ('u', 's', 'b', 's')

typedef struct {
  UINTN                         Signature;
  EFI_HANDLE                    ControllerHandle;
  EFI_DEVICE_PATH_PROTOCOL      *DevicePath;
  EFI_DEVICE_PATH_PROTOCOL      *ParentDevicePath;
  UART_DEVICE_PATH              UartDevicePath;
  UART_FLOW_CONTROL_DEVICE_PATH FlowControlDevicePath;
  EFI_USB_IO_PROTOCOL           *UsbIo;
  EFI_USB_INTERFACE_DESCRIPTOR  InterfaceDescriptor;
  EFI_USB_ENDPOINT_DESCRIPTOR   InEndpointDescriptor;
  EFI_USB_ENDPOINT_DESCRIPTOR   OutEndpointDescriptor;
  EFI_UNICODE_STRING_TABLE      *ControllerNameTable;
  UINT32                        DataBufferHead;
  UINT32                        DataBufferTail;
  UINT8                         *DataBuffer;
  EFI_SERIAL_IO_PROTOCOL        SerialIo;
  BOOLEAN                       Shutdown;
  EFI_EVENT                     PollingLoop;
  UINT32                        ControlBits;
  PREVIOUS_ATTRIBUTES           LastSettings;
  CONTROL_BITS                  ControlValues;
  STATUS_BITS                   StatusValues;
  UINT8                         ReadBuffer[512];
} USB_SER_DEV;

#define USB_SER_DEV_FROM_THIS(a) \
  CR(a, USB_SER_DEV, SerialIo, USB_SER_DEV_SIGNATURE)

//
// Global Variables
//
extern EFI_DRIVER_BINDING_PROTOCOL   gUsbSerialDriverBinding;
extern EFI_COMPONENT_NAME_PROTOCOL   gUsbSerialComponentName;
extern EFI_COMPONENT_NAME2_PROTOCOL  gUsbSerialComponentName2;

//
// Functions of Driver Binding Protocol
//
/**
  Check whether USB Serial driver supports this device.

  @param  This[in]                   The USB Serial driver binding protocol.
  @param  Controller[in]             The controller handle to check.
  @param  RemainingDevicePath[in]    The remaining device path.

  @retval EFI_SUCCESS                The driver supports this controller.
  @retval other                      This device isn't supported.

**/
EFI_STATUS
EFIAPI
UsbSerialDriverBindingSupported (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
  );

/**
  Starts the Serial device with this driver.

  This function produces Serial IO Protocol and initializes the USB
  Serial device to manage this USB Serial device.

  @param  This[in]                   The USB Serial driver binding instance.
  @param  Controller[in]             Handle of device to bind driver to.
  @param  RemainingDevicePath[in]    Optional parameter use to pick a specific
                                     child device to start.

  @retval EFI_SUCCESS                The controller is controlled by the USB
                                     Serial driver.
  @retval EFI_UNSUPPORTED            No suitable bulk endpoints were found.
  @retval Other                      This controller cannot be started.

**/
EFI_STATUS
EFIAPI
UsbSerialDriverBindingStart (
  IN EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN EFI_HANDLE                   Controller,
  IN EFI_DEVICE_PATH_PROTOCOL     *RemainingDevicePath
  );

/**
  Stop the USB Serial device handled by this driver.

  @param  This[in]                   The USB Serial driver binding protocol.
  @param  Controller[in]             The controller to release.
  @param  NumberOfChildren[in]       The number of handles in ChildHandleBuffer.
  @param  ChildHandleBuffer[in]      The array of child handles.

  @retval EFI_SUCCESS                The device was stopped.
  @retval EFI_UNSUPPORTED            Serial IO Protocol is not installed on
                                     Controller.
  @retval EFI_DEVICE_ERROR           The device could not be stopped.
  @retval Others                     Failed to uninstall protocols.

**/
EFI_STATUS
EFIAPI
UsbSerialDriverBindingStop (
  IN  EFI_DRIVER_BINDING_PROTOCOL  *This,
  IN  EFI_HANDLE                   Controller,
  IN  UINTN                        NumberOfChildren,
  IN  EFI_HANDLE                   *ChildHandleBuffer
  );

//
// Serial IO Protocol Member Functions
//
EFI_STATUS
EFIAPI
SerialReset (
  IN EFI_SERIAL_IO_PROTOCOL  *This
  );

EFI_STATUS
EFIAPI
SetControlBits (
  IN EFI_SERIAL_IO_PROTOCOL  *This,
  IN UINT32                  Control
  );

EFI_STATUS
EFIAPI
SetAttributes (
  IN EFI_SERIAL_IO_PROTOCOL  *This,
  IN UINT64                  BaudRate,
  IN UINT32                  ReceiveFifoDepth,
  IN UINT32                  Timeout,
  IN EFI_PARITY_TYPE         Parity,
  IN UINT8                   DataBits,
  IN EFI_STOP_BITS_TYPE      StopBits
  );

EFI_STATUS
EFIAPI
GetControlBits (
  IN EFI_SERIAL_IO_PROTOCOL  *This,
  OUT UINT32                 *Control
  );

EFI_STATUS
EFIAPI
ReadSerialIo (
  IN EFI_SERIAL_IO_PROTOCOL  *This,
  IN OUT UINTN               *BufferSize,
  OUT VOID                   *Buffer
  );

EFI_STATUS
EFIAPI
WriteSerialIo (
  IN EFI_SERIAL_IO_PROTOCOL  *This,
  IN OUT UINTN               *BufferSize,
  IN VOID                    *Buffer
  );

//
// Component Name Protocol member functions
//
EFI_STATUS
EFIAPI
UsbSerialComponentNameGetDriverName (
  IN  EFI_COMPONENT_NAME2_PROTOCOL  *This,
  IN  CHAR8                         *Language,
  OUT CHAR16                        **DriverName
  );

EFI_STATUS
EFIAPI
UsbSerialComponentNameGetControllerName (
  IN  EFI_COMPONENT_NAME2_PROTOCOL  *This,
  IN  EFI_HANDLE                    ControllerHandle,
  IN  EFI_HANDLE                    ChildHandle      OPTIONAL,
  IN  CHAR8                         *Language,
  OUT CHAR16                        **ControllerName
  );

#endif // _PL2303_USB_SERIAL_DRIVER_H_
