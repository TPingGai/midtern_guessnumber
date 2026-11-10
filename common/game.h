#ifndef GAME_H
#define GAME_H

// 檢查是否為四位不重複數字
int game_is_valid_number(const char *number);

// 計算幾 A 幾 B
int game_check_guess(const char *guess,
                     const char *answer);

// 產生四位不重複的隨機答案
void game_generate_number(char answer[5]);

#endif
