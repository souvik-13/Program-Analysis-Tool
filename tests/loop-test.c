/**
 * Test file: Loop with nested conditions
 * This file tests CFG construction with loops and branches
 */

int loop_test(int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++)
    {
        if (i % 2 == 0)
        {
            sum += i;
        }
        else
        {
            sum -= i;
        }
    }

    return sum;
}

int while_test(int x)
{
    int result = 1;

    while (x > 0)
    {
        result *= x;
        x--;
    }

    return result;
}

int main()
{
    int a = loop_test(10);
    int b = while_test(5);
    return a + b;
}
