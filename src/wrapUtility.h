#include <Wire.h>
#include <U8g2lib.h>

// U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);


// Draws word-wrapped text within a given width.
// x, y     — top-left origin (y is the baseline of the first line)
// maxWidth — pixel width to wrap within (e.g. 128 for full screen)
// lineH    — pixels between baselines (e.g. 12 for an 8px font)
void drawWrapped(int16_t x, int16_t y, uint8_t maxWidth, uint8_t lineH, const char *text, U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2)
{
  char word[32];
  char line[64] = "";
  uint8_t curX = x;
  uint8_t curY = y;
  const char *ptr = text;

  while (*ptr)
  {
    // Extract next word
    uint8_t i = 0;
    while (*ptr && *ptr != ' ' && *ptr != '\n')
      word[i++] = *ptr++;
    word[i] = '\0';
    if (*ptr == ' ' || *ptr == '\n')
      ptr++;

    // Build candidate line
    char candidate[64];
    if (strlen(line) == 0)
      snprintf(candidate, sizeof(candidate), "%s", word);
    else
      snprintf(candidate, sizeof(candidate), "%s %s", line, word);

    if (u8g2.getStrWidth(candidate) <= maxWidth)
    {
      // Word fits — add to current line
      strncpy(line, candidate, sizeof(line));
    }
    else
    {
      // Word doesn't fit — flush current line and start new one
      if (strlen(line) > 0)
      {
        u8g2.drawStr(x, curY, line);
        curY += lineH;
      }
      strncpy(line, word, sizeof(line));
    }
  }

  // Draw the last remaining line
  if (strlen(line) > 0)
    u8g2.drawStr(x, curY, line);
}