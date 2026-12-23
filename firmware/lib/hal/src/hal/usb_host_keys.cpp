#include "hal/usb_host_keys.h"

#include <Arduino.h>
// Order matters: the PIO USB header before Adafruit TinyUSB.
#include <pio_usb.h>
#include <usb_definitions.h>
#include <Adafruit_TinyUSB.h>
#include <hardware/clocks.h>
#include <hardware/dma.h>
#include <hardware/gpio.h>
#include <hardware/structs/pads_bank0.h>
#include <hardware/sync.h>
#include <pico/time.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

// Pico-PIO-USB's root port state (pio_usb_ll.h doesn't compile as C++).
extern "C" root_port_t pio_usb_root_port[PIO_USB_ROOT_PORT_CNT];

namespace carmi::hal {

UsbHostKeys usbHostKeys;

namespace {
Adafruit_USBH_Host usbHost;
}

bool UsbHostKeys::begin(uint8_t pinDp) {
  const uint32_t hz = clock_get_hz(clk_sys);
  if (hz % 120000000UL != 0) {
    log("USB host: CPU clock is %lu Hz; PIO USB needs 120 or 240 MHz", (unsigned long)hz);
    return false;
  }
  pio_usb_configuration_t cfg = PIO_USB_DEFAULT_CONFIG;
  pinDp_ = pinDp;
  cfg.pin_dp = pinDp;
  // Hand it a DMA channel nobody has claimed (it claims the channel itself).
  const int ch = dma_claim_unused_channel(true);
  dma_channel_unclaim(uint(ch));
  cfg.tx_ch = uint8_t(ch);
  usbHost.configure_pio_usb(1, &cfg);
  usbHost.begin(1);
  log("USB host: listening on GP%u (D+) / GP%u (D-)", pinDp, pinDp + 1);
  return true;
}

void UsbHostKeys::task() { usbHost.task(); }

void UsbHostKeys::lineState(char* out, size_t len) const {
  // PIO USB inverts these pins' input; undo that so 1 means the line is high.
  // Briefly drop input-enable first (RP2350 erratum E9), as the library does.
  hw_clear_bits(&pads_bank0_hw->io[pinDp_], PADS_BANK0_GPIO0_IE_BITS);
  hw_clear_bits(&pads_bank0_hw->io[pinDp_ + 1], PADS_BANK0_GPIO0_IE_BITS);
  busy_wait_us_32(2);
  hw_set_bits(&pads_bank0_hw->io[pinDp_], PADS_BANK0_GPIO0_IE_BITS);
  hw_set_bits(&pads_bank0_hw->io[pinDp_ + 1], PADS_BANK0_GPIO0_IE_BITS);
  const int dp = gpio_get(pinDp_) ? 0 : 1, dm = gpio_get(pinDp_ + 1) ? 0 : 1;
  const root_port_t* root = &pio_usb_root_port[0];
  snprintf(out, len, "USB host: D+ %d, D- %d, frame %lu, port %s%s", dp, dm,
           (unsigned long)pio_usb_host_get_frame_number(), root->initialized ? "ready" : "NOT initialised",
           !root->initialized ? "" : root->connected ? (root->is_fullspeed ? ", device (full speed)" : ", device (low speed)")
                                                     : ", no device");
}

void UsbHostKeys::deviceMounted(uint8_t dev) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(dev, &vid, &pid);
  log("USB device connected: address %u, %04x:%04x", dev, vid, pid);
}

void UsbHostKeys::deviceUnmounted(uint8_t dev) { log("USB device disconnected: address %u", dev); }

void UsbHostKeys::log(const char* fmt, ...) {
  LogLine l;
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(l.text, sizeof l.text, fmt, ap);
  va_end(ap);
  logs_.push(l);
}

bool UsbHostKeys::popLog(char (&line)[96]) {
  LogLine l;
  if (!logs_.pop(l)) return false;
  memcpy(line, l.text, sizeof line);
  return true;
}

void UsbHostKeys::mounted(uint8_t dev, uint8_t instance, uint8_t protocol) {
  uint16_t vid = 0, pid = 0;
  tuh_vid_pid_get(dev, &vid, &pid);
  if (instance < kMaxInstances) protocol_[instance] = protocol;
  static const char* const names[] = {"other", "keyboard", "mouse"};
  log("USB HID mounted: %04x:%04x instance %u (%s)", vid, pid, instance, names[protocol < 3 ? protocol : 0]);
  if (protocol == 1) decoder_.reset();
  tuh_hid_receive_report(dev, instance);
}

void UsbHostKeys::unmounted(uint8_t dev, uint8_t instance) {
  log("USB HID unmounted: device %u instance %u", dev, instance);
  if (instance < kMaxInstances && protocol_[instance] == 1) {
    // Release anything still held.
    const uint8_t empty[8] = {};
    ui::InputEvent ev[16];
    const size_t n = decoder_.feed(empty, sizeof empty, ev, 16);
    for (size_t i = 0; i < n; ++i) events_.push(ev[i]);
  }
  if (instance < kMaxInstances) protocol_[instance] = 0;
}

void UsbHostKeys::report(uint8_t dev, uint8_t instance, const uint8_t* data, uint16_t len) {
  // Raw report in the log, to see what the macropad's keys and knobs send.
  char hex[64];
  size_t k = 0;
  for (uint16_t i = 0; i < len && k + 3 < sizeof hex; ++i) k += size_t(snprintf(hex + k, sizeof hex - k, "%02x ", data[i]));
  hex[k] = 0;
  log("HID %u: %s", instance, hex);

  if (instance < kMaxInstances && protocol_[instance] == 1) {
    ui::InputEvent ev[16];
    const size_t n = decoder_.feed(data, len, ev, 16);
    for (size_t i = 0; i < n; ++i) events_.push(ev[i]);
  }
  tuh_hid_receive_report(dev, instance);
}

}  // namespace carmi::hal

// TinyUSB host callbacks (run inside usbHost.task() on core 1).
extern "C" {

void tuh_mount_cb(uint8_t dev_addr) { carmi::hal::usbHostKeys.deviceMounted(dev_addr); }

void tuh_umount_cb(uint8_t dev_addr) { carmi::hal::usbHostKeys.deviceUnmounted(dev_addr); }

void tuh_hid_mount_cb(uint8_t dev_addr, uint8_t instance, uint8_t const* /*desc*/, uint16_t /*len*/) {
  carmi::hal::usbHostKeys.mounted(dev_addr, instance, tuh_hid_interface_protocol(dev_addr, instance));
}

void tuh_hid_umount_cb(uint8_t dev_addr, uint8_t instance) { carmi::hal::usbHostKeys.unmounted(dev_addr, instance); }

void tuh_hid_report_received_cb(uint8_t dev_addr, uint8_t instance, uint8_t const* report, uint16_t len) {
  carmi::hal::usbHostKeys.report(dev_addr, instance, report, len);
}

}  // extern "C"
