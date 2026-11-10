#include <string.h>
#include "game.h"
#include <stdlib.h>

// 檢查四位不重複數字
int game_is_valid_number(const char *number)
{
    if (number == NULL)
        return 0;

    if (strlen(number) != 4)
        return 0;

    for (int i = 0; i < 4; i++)
    {
        // 必須是 0 到 9
        if (number[i] < '0' || number[i] > '9')
            return 0;

        // 不允許重複數字
        for (int j = i + 1; j < 4; j++)
        {
            if (number[i] == number[j])
                return 0;
        }
    }

    return 1;
}

// 計算幾 A 幾 B
int game_check_guess(const char *guess,
                     const char *answer)
{
    if (!game_is_valid_number(guess) ||
        !game_is_valid_number(answer))
    {
        return -1;
    }

    int a = 0;
    int b = 0;

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (guess[i] == answer[j])
            {
                if (i == j)
                    a++;
                else
                    b++;
            }
        }
    }

    return a * 10 + b;
}
// 產生四位不重複的隨機答案
void game_generate_number(char answer[5])
{
    char digits[] = "0123456789";

    // 將 0~9 的數字隨機打亂
    for (int i = 9; i > 0; i--)
    {
        int j = rand() % (i + 1);

        char temp = digits[i];
        digits[i] = digits[j];
        digits[j] = temp;
    }

    // 取出前四個數字
    for (int i = 0; i < 4; i++)
    {
        answer[i] = digits[i];
    }

    // 字串結束字元
    answer[4] = '\0';
}

