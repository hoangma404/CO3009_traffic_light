#include "env_display.h"
#include "dht20.h"
#include "global.h"
#include "lcd.h"

static uint8_t append_u32(char *dst, uint8_t pos, uint32_t value)
{
    char digits[10];
    uint8_t count = 0U;
    // Tách chữ số từ hàng đơn vị, sau đó ghi ngược để tạo chuỗi theo thứ tự
    do {
        digits[count++] = (char)('0' + value % 10U);
        value /= 10U;
    } while (value != 0U && count < sizeof digits);

    while (count > 0U) dst[pos++] = digits[--count];
    return pos;
}



//Cập nhật dòng LCD thứ hai; bỏ qua khi TUNING đang dùng dòng này
void env_display_run(void)
{
    char s[17];
    float t, h;
    int32_t t10;
    int32_t h10;
    uint32_t t_abs;
    uint8_t n = 0U;


    if (mode == MODE_TUNING) return;
    if (dht20_get(&t, &h)) {
        // Làm tròn đến 0,1; chuyển sang số nguyên để định dạng mà không cần printf số thực.
        t10 = (int32_t)(t * 10.0f + (t >= 0.0f ? 0.5f : -0.5f));
        h10 = (int32_t)(h * 10.0f + 0.5f);
        // Tách dấu khỏi độ lớn để xử lý nhiệt độ âm.
        t_abs = (uint32_t)(t10 < 0 ? -t10 : t10);

        // Tạo chuỗi nhiệt độ và độ ẩm với một chữ số thập phân.
        s[n++] = 'T';
        if (t10 < 0) s[n++] = '-';
        n = append_u32(s, n, t_abs / 10U);
        s[n++] = '.';
        s[n++] = (char)('0' + t_abs % 10U);
        s[n++] = 'C';
        s[n++] = ' ';
        s[n++] = 'H';
        n = append_u32(s, n, (uint32_t)h10 / 10U);
        s[n++] = '.';
        s[n++] = (char)('0' + (uint32_t)h10 % 10U);
        s[n++] = '%';
        s[n] = '\0';
    } else {
        // Không hiển thị giá trị cũ nếu cảm biến chưa có mẫu hợp lệ.
        lcd_print_line(1U, "T:--.-C H:--.-%");
        return;
    }
    lcd_print_line(1, s);
}
