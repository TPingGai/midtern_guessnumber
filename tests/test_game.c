#include <stdio.h>
#include <assert.h>
#include "game.h"
#include <stdlib.h>
int main(void)
{
    printf("=== Game Logic Test ===\n");

    // 測試輸入檢查
    assert(game_is_valid_number("1234") == 1);
    assert(game_is_valid_number("1123") == 0);
    assert(game_is_valid_number("12a4") == 0);
    assert(game_is_valid_number("123") == 0);

    printf("Number validation: PASS\n");

    // 測試 A、B 計算
    assert(game_check_guess("1234", "1234") == 40);
    assert(game_check_guess("1243", "1234") == 22);
    assert(game_check_guess("5678", "1234") == 0);
    assert(game_check_guess("1123", "1234") == -1);

    printf("A/B calculation: PASS\n");
    // 測試隨機答案產生
    char answer[5];

    srand(12345);

    printf("\n=== Random Number Test ===\n");

    for (int i = 0; i < 10; i++)
{
        game_generate_number(answer);

        printf("Generated answer: %s\n", answer);

        assert(game_is_valid_number(answer) == 1);
}

    printf("Random number generation: PASS\n");
    printf("All tests passed!\n");

    return 0;
}
