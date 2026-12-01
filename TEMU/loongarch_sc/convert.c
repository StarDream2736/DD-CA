#include <stdio.h>
#include <stdlib.h>

static int convert_image(const char *input_path, const char *output_path)
{
    FILE *input = fopen(input_path, "rb");
    if (input == NULL) {
        perror(input_path);
        return EXIT_FAILURE;
    }

    FILE *output = fopen(output_path, "w");
    if (output == NULL) {
        perror(output_path);
        fclose(input);
        return EXIT_FAILURE;
    }

    fputs("memory_initialization_radix = 16;\nmemory_initialization_vector =\n", output);
    unsigned char word[4];
    size_t count;
    while ((count = fread(word, 1, sizeof(word), input)) != 0) {
        for (size_t i = 0; i < count; i++) {
            fprintf(output, "%02x", word[i]);
        }
        if (count == sizeof(word)) {
            fputc('\n', output);
        }
    }

    int input_error = ferror(input);
    int output_error = ferror(output);
    fclose(input);
    if (fclose(output) == EOF) {
        output_error = 1;
    }
    if (input_error) {
        fprintf(stderr, "Cannot read '%s'\n", input_path);
    }
    if (output_error) {
        fprintf(stderr, "Cannot write '%s'\n", output_path);
    }

    return input_error || output_error ? EXIT_FAILURE : EXIT_SUCCESS;
}

int main(int argc, char *argv[])
{
    if (argc != 5) {
        fprintf(stderr, "Usage: %s INST_BIN INST_COE DATA_BIN DATA_COE\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (convert_image(argv[1], argv[2]) != EXIT_SUCCESS) {
        return EXIT_FAILURE;
    }
    return convert_image(argv[3], argv[4]);
}
