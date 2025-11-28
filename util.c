void parse_file(FILE *f, int input[][2], int *n, int *PARTITION_SIZE)
{
    // Read initial partition size
    if (fscanf(f, "%d", PARTITION_SIZE) != 1) {
        fprintf(stderr, "Error: Failed to read initial partition size\n");
        exit(1);
    }

    printf("PARTITION_SIZE = %d\n", *PARTITION_SIZE);

    // Read commands until fscanf fails (EOF)
    int pid, size;
    while (1) {
        int r = fscanf(f, "%d %d", &pid, &size);
        if (r != 2) break;      // Stop on EOF or malformed line

        input[*n][0] = pid;
        input[*n][1] = size;
        *n += 1;
    }
}
