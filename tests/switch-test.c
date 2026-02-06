/**
 * Test file: Switch statement
 * Tests CFG with multiple branches from a single point
 */

int switch_test(int x)
{
    int result;

    switch (x)
    {
    case 1:
        result = 10;
        break;
    case 2:
        result = 20;
        break;
    case 3:
        result = 30;
        break;
    default:
        result = 0;
        break;
    }

    return result;
}

int main()
{
    return switch_test(2);
}
