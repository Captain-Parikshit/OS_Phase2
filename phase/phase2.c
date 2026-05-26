#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

char M[300][4], IR[4], R[4];
int IC, PTR;
int SI, PI, TI;
int TTC, LLC, TTL, TLL;
bool C;
int used[30];

FILE *fin, *fout;

int allocate()
{
    int r;

    while (1)
    {
        r = rand() % 30;

        if (used[r] == 0)
        {
            used[r] = 1;
            return r;
        }
    }
}

void displayMemory()
{
    int i, j;

    printf("\nMEMORY\n");

    for (i = 0; i < 300; i++)
    {
        printf("%3d : ", i);

        for (j = 0; j < 4; j++)
            printf("%c ", M[i][j]);

        printf("\n");
    }
}

void init()
{
    int i, j;

    for (i = 0; i < 300; i++)
    {
        for (j = 0; j < 4; j++)
        {
            M[i][j] = '`';
        }
    }

    for (i = 0; i < 4; i++)
    {
        IR[i] = '`';
        R[i] = '`';
    }

    for (i = 0; i < 30; i++)
    {
        used[i] = 0;
    }

    IC = 0;

    SI = 0;
    PI = 0;
    TI = 0;

    TTC = 0;
    LLC = 0;

    C = false;

    int frame = allocate();

    PTR = frame * 10;

    for (i = 0; i < 10; i++)
    {
        for (j = 0; j < 4; j++)
        {
            M[PTR + i][j] = '*';
        }
    }
}

int addressMap(int VA)
{
    if (VA < 0 || VA >= 100)
    {
        PI = 2;
        return -1;
    }

    int page = VA / 10;
    int offset = VA % 10;

    if (M[PTR + page][0] == '*')
    {
        PI = 3;
        return -1;
    }

    int frame = (M[PTR + page][2] - '0') * 10 +
                (M[PTR + page][3] - '0');

    return frame * 10 + offset;
}

void TERMINATE(char msg[])
{
    fprintf(fout, "%s\n\n", msg);
}

void READ(int RA)
{
    char line[100];

    if (fgets(line, sizeof(line), fin) == NULL)
    {
        TERMINATE("Out of Data");
        return;
    }

    if (strncmp(line, "$END", 4) == 0)
    {
        TERMINATE("Out of Data");
        return;
    }

    line[strcspn(line, "\n")] = '\0';

    int i, j;
    int k = 0;

    for (i = 0; i < 10; i++)
    {
        for (j = 0; j < 4; j++)
        {
            if (line[k] != '\0')
            {
                M[RA + i][j] = line[k];
                k++;
            }
            else
            {
                M[RA + i][j] = '`';
            }
        }
    }
}

void WRITE(int RA)
{
    int i, j;

    LLC++;

    if (LLC > TLL)
    {
        TERMINATE("Line Limit Exceeded");
        return;
    }

    for (i = RA; i < RA + 10; i++)
    {
        for (j = 0; j < 4; j++)
        {
            if (M[i][j] != '`')
            {
                fputc(M[i][j], fout);
            }
        }
    }

    fprintf(fout, "\n");
}

void MOS(int RA)
{
    if (TI == 0)
    {
        if (PI == 1)
        {
            TERMINATE("Operation Code Error");
            return;
        }

        if (PI == 2)
        {
            TERMINATE("Operand Error");
            return;
        }

        if (PI == 3)
        {
            if ((IR[0] == 'G' && IR[1] == 'D') ||
                (IR[0] == 'S' && IR[1] == 'R'))
            {
                int frame = allocate();

                int page = ((IR[2] - '0') * 10 +
                           (IR[3] - '0')) / 10;

                M[PTR + page][0] = '0';
                M[PTR + page][1] = '0';
                M[PTR + page][2] = frame / 10 + '0';
                M[PTR + page][3] = frame % 10 + '0';

                PI = 0;
                return;
            }
            else
            {
                TERMINATE("Invalid Page Fault");
                return;
            }
        }

        if (SI == 1)
        {
            READ(RA);
        }
        else if (SI == 2)
        {
            WRITE(RA);
        }
        else if (SI == 3)
        {
            TERMINATE("Program Terminated Normally");
        }
    }
    else
    {
        TERMINATE("Time Limit Exceeded");
    }

    SI = 0;
    PI = 0;
}

void execute()
{
    int terminate = 0;

    while (!terminate)
    {
        PI = 0;
        SI = 0;

        int RA = addressMap(IC);

        if (PI != 0)
        {
            MOS(RA);
            break;
        }

        int i;

        for (i = 0; i < 4; i++)
        {
            IR[i] = M[RA][i];
        }

        IC++;

        if (IR[0] == 'H')
        {
            SI = 3;
            MOS(RA);
            break;
        }

        if (!isdigit(IR[2]) || !isdigit(IR[3]))
        {
            PI = 2;
            MOS(RA);
            break;
        }

        int operand = (IR[2] - '0') * 10 +
                      (IR[3] - '0');

        int realAddr = addressMap(operand);

        if (PI == 3)
        {
            MOS(realAddr);

            if (PI != 0)
                break;

            realAddr = addressMap(operand);
        }

        else if (PI != 0)
        {
            MOS(realAddr);
            break;
        }

        if (IR[0] == 'L' && IR[1] == 'R')
        {
            for (i = 0; i < 4; i++)
            {
                R[i] = M[realAddr][i];
            }
        }

        else if (IR[0] == 'S' && IR[1] == 'R')
        {
            for (i = 0; i < 4; i++)
            {
                M[realAddr][i] = R[i];
            }
        }

        else if (IR[0] == 'C' && IR[1] == 'R')
        {
            C = true;

            for (i = 0; i < 4; i++)
            {
                if (R[i] != M[realAddr][i])
                {
                    C = false;
                    break;
                }
            }
        }

        else if (IR[0] == 'B' && IR[1] == 'T')
        {
            if (C)
            {
                IC = operand;
            }
        }

        else if (IR[0] == 'G' && IR[1] == 'D')
        {
            SI = 1;
            MOS(realAddr);
        }

        else if (IR[0] == 'P' && IR[1] == 'D')
        {
            SI = 2;
            MOS(realAddr);
        }

        else
        {
            PI = 1;
            MOS(realAddr);
            break;
        }

        TTC++;

        if (TTC > TTL)
        {
            TI = 2;
            MOS(realAddr);
            break;
        }
    }
}

int load()
{
    bool found = false;

    char line[100];

    while (fgets(line, sizeof(line), fin))
    {
        if (strncmp(line, "$AMJ", 4) == 0)
        {
            found = true;

            init();

            char ttl[5], tll[5];

            strncpy(ttl, line + 8, 4);
            ttl[4] = '\0';

            strncpy(tll, line + 12, 4);
            tll[4] = '\0';

            TTL = atoi(ttl);
            TLL = atoi(tll);

            break;
        }
    }

    if (!found)
        return 0;

    int page = 0;

    while (fgets(line, sizeof(line), fin))
    {
        line[strcspn(line, "\n")] = '\0';

        if (strncmp(line, "$DTA", 4) == 0)
        {
            break;
        }

        int frame = allocate();

        M[PTR + page][0] = '0';
        M[PTR + page][1] = '0';
        M[PTR + page][2] = frame / 10 + '0';
        M[PTR + page][3] = frame % 10 + '0';

        int i, j;
        int k = 0;

        for (i = 0; i < strlen(line);)
        {
            for (j = 0; j < 4; j++)
            {
                M[frame * 10 + k][j] = '`';
            }

            if (line[i] == 'H')
            {
                M[frame * 10 + k][0] = 'H';
                M[frame * 10 + k][1] = ' ';
                M[frame * 10 + k][2] = ' ';
                M[frame * 10 + k][3] = ' ';

                k++;
                break;
            }

            for (j = 0; j < 4 && (i + j) < strlen(line); j++)
            {
                M[frame * 10 + k][j] = line[i + j];
            }

            i += 4;
            k++;
        }

        page++;
    }

    IC = 0;

    return 1;
}

int main()
{
    srand(time(NULL));

    fin = fopen("input_phase_2.txt", "r");
    fout = fopen("output_phase_2.txt", "w");

    if (fin == NULL)
    {
        printf("Input file not found\n");
        return 1;
    }

    while (load())
    {
        execute();
        displayMemory();
    }

    fclose(fin);
    fclose(fout);

    return 0;
}