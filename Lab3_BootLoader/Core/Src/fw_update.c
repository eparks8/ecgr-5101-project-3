#include "fw_update.h"
#include "flash_writer.h"
#include "stm32l4xx_hal.h"

/* The first 8 bytes of the image (stack pointer and reset vector) are written
 * last. If a transfer stops early, 0x08010000 stays 0xFFFFFFFF and
 * JumpToApplication() will not start the half-written image. */
static uint8_t first8[8];
static uint8_t chunk[8];   /* copy of the double word being filled, for the read-back check */
static FlashWriter writer;
static uint32_t size;
static uint32_t count;

/* True if the 8 bytes at addr are data[0..n-1] followed by 0xFF padding. */
static bool check(uint32_t addr, const uint8_t *data, uint32_t n)
{
  for (uint32_t i = 0U; i < 8U; i++)
  {
    uint8_t expected = (i < n) ? data[i] : 0xFFU;
    if (*(volatile uint8_t *)(addr + i) != expected)
    {
      return false;
    }
  }
  return true;
}

bool fw_update_begin(uint32_t image_size)
{
  if (image_size == 0U || image_size > FW_APP_MAX_SIZE)
  {
    return false;
  }
  /* A leftover error flag would make the first erase fail. */
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
  if (!erase_region(FW_APP_START, FW_APP_END - 1U))
  {
    return false;
  }
  size = image_size;
  count = 0U;
  flash_writer_init(&writer, FW_APP_START + 8U);
  return true;
}

bool fw_update_write(uint8_t byte)
{
  if (count < 8U)
  {
    first8[count++] = byte;
    return true;
  }
  uint32_t addr = writer.current_address;
  chunk[writer.buffer_offset] = byte;
  flash_writer_push(&writer, byte);
  count++;
  if (writer.buffer_offset == 0U)   /* the writer just programmed 8 bytes */
  {
    return check(addr, chunk, 8U);
  }
  return true;
}

bool fw_update_finish(void)
{
  /* Last partial double word; the writer pads it with 0xFF. */
  if (writer.buffer_offset != 0U)
  {
    uint32_t addr = writer.current_address;
    uint32_t tail = writer.buffer_offset;
    flash_writer_flush(&writer);
    if (!check(addr, chunk, tail))
    {
      return false;
    }
  }

  /* Vector table last. */
  uint32_t n = (size < 8U) ? size : 8U;
  FlashWriter head;
  flash_writer_init(&head, FW_APP_START);
  for (uint32_t i = 0U; i < n; i++)
  {
    flash_writer_push(&head, first8[i]);
  }
  flash_writer_flush(&head);
  return check(FW_APP_START, first8, n);
}
