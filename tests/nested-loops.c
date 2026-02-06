/**
 * Test file: Nested loops
 * Tests complex CFG with nested control structures
 */

int nested_loops(int n, int m)
{
    int count = 0;

    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < m; j++)
        {
            if (i == j)
            {
                count++;
            }
        }
    }

    return count;
}

int main()
{
    return nested_loops(5, 5);
}
