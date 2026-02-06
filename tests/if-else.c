#include <stdio.h>

int if_else_test(int x)
{
    if (x > 0)
    {
        return 1;
    }
    else
    {
        return -1;
    }
}

int nested_if_else_test(int x, int y)
{
    if (x > 0)
    {
        if (y > 0)
        {
            return 1;
        }
        else
        {
            return 2;
        }
    }
    else
    {
        if (y > 0)
        {
            return 3;
        }
        else
        {
            return 4;
        }
    }
}

int main()
{
    int a;
    scanf("%d", &a);

    int result = if_else_test(a);
    printf("if_else_test(%d) = %d\n", a, result);

    int result2 = nested_if_else_test(a, a - 1);
    printf("nested_if_else_test(%d, %d) = %d\n", a, a - 1, result2);
}