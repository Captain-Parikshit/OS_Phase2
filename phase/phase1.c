#include <stdio.h>
#include <string.h>

char M[100][4];
char IR[4];
char R[4];
int IC;
int C;

FILE *fin, *fout;

void LOAD();
void INIT();
void EXECUTE();
void MOS(int);
void READ(int);
void WRITE(int);

int main()
{
    fin = fopen("input.txt", "r");
    fout = fopen("output.txt", "w");

    if (fin == NULL)
    {
        printf("Input file not found\n");
        return 1;
    }

    LOAD();

    fclose(fin);
    fclose(fout);

    return 0;
}

void LOAD()
{
    char buffer[41];
    int m = 0;

    while (fgets(buffer, 41, fin))
    {
        if (strncmp(buffer, "$AMJ", 4) == 0)
        {
            INIT();
            m = 0;
        }

        else if (strncmp(buffer, "$DTA", 4) == 0)
        {
            EXECUTE();
        }

        else if (strncmp(buffer, "$END", 4) == 0)
        {
            break;
        }

        else
        {
            for (int i = 0; i < strlen(buffer) && buffer[i] != '\n'; i += 4)
            {
                for (int j = 0; j < 4; j++)
                {
                    if ((i + j) >= strlen(buffer) ||
                        buffer[i + j] == '\n' ||
                        buffer[i + j] == '\0')
                    {
                        M[m][j] = ' ';
                    }
                    else
                    {
                        M[m][j] = buffer[i + j];
                    }
                }

                m++;
            }
        }
    }
}

void INIT()
{
    for (int i = 0; i < 100; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            M[i][j] = ' ';
        }
    }

    for (int i = 0; i < 4; i++)
    {
        IR[i] = ' ';
        R[i] = ' ';
    }

    IC = 0;
    C = 0;
}

void EXECUTE()
{
    while (1)
    {
        // FETCH
        for (int i = 0; i < 4; i++)
        {
            IR[i] = M[IC][i];
        }

        IC++;

        // HALT
        if (IR[0] == 'H')
        {
            MOS(3);
            break;
        }

        int addr = (IR[2] - '0') * 10 + (IR[3] - '0');

        // DECODE + EXECUTE

        if (IR[0] == 'L' && IR[1] == 'R')
        {
            for (int i = 0; i < 4; i++)
            {
                R[i] = M[addr][i];
            }
        }

        else if (IR[0] == 'S' && IR[1] == 'R')
        {
            for (int i = 0; i < 4; i++)
            {
                M[addr][i] = R[i];
            }
        }

        else if (IR[0] == 'C' && IR[1] == 'R')
        {
            if (memcmp(R, M[addr], 4) == 0)
                C = 1;
            else
                C = 0;
        }

        else if (IR[0] == 'B' && IR[1] == 'T')
        {
            if (C == 1)
            {
                IC = addr;
            }
        }

        else if (IR[0] == 'G' && IR[1] == 'D')
        {
            MOS(1);
        }

        else if (IR[0] == 'P' && IR[1] == 'D')
        {
            MOS(2);
        }
    }
}

void MOS(int SI)
{
    int addr = (IR[2] - '0') * 10 + (IR[3] - '0');

    if (SI == 1)
    {
        READ(addr);
    }

    else if (SI == 2)
    {
        WRITE(addr);
    }

    else if (SI == 3)
    {
        fprintf(fout, "\n\n");
    }
}

void READ(int addr)
{
    char buffer[41];

    if (fgets(buffer, 41, fin) == NULL)
        return;

    int k = 0;

    for (int i = 0; i < 10; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (buffer[k] == '\n' || buffer[k] == '\0')
            {
                M[addr + i][j] = ' ';
            }
            else
            {
                M[addr + i][j] = buffer[k];
            }

            k++;

            if (buffer[k - 1] == '\n' || buffer[k - 1] == '\0')
            {
                return;
            }
        }
    }
}

void WRITE(int addr)
{
    for (int i = 0; i < 10; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            char ch = M[addr + i][j];

            if (ch != '\0')
            {
                fputc(ch, fout);
            }
        }
    }

    fprintf(fout, "\n");
}