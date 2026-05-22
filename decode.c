#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "decode.h"
#include "common.h"

// ------------------ Read and validate arguments ------------------
Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo)
{
    // Step 1: stego image file (mandatory)
    if (argc < 3)
    {
        printf("ERROR: Stego image file not provided\n");
        return d_failure;
    }

    if (strstr(argv[2], ".bmp") != NULL)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Stego image must be a .bmp file\n");
        return d_failure;
    }

    // Step 2: optional output secret file
    if (argc >= 4)
    {
        decInfo->secret_fname = argv[3];
    }
    else
    {
        decInfo->secret_fname = "decoded"; // default
    }

    return d_success;
}

// ------------------ Open Stego Image ------------------
Status openfiles(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Error opening stego image");
        return e_failure;
    }
    return e_success;
}

// ------------------ Skip BMP header ------------------
void skip_header(FILE *fptr)
{
    fseek(fptr, 54, SEEK_SET);
}

// ------------------ Decode a byte from 8 LSBs ------------------
char decode_byte_to_lsb(char *buffer)
{
    char ch = 0;
    for (int i = 0; i < 8; i++)
    {
        ch |= ((buffer[i] & 1) << (7 - i));
    }
    return ch;
}

// ------------------ Decode 32-bit integer from 32 LSBs ------------------
long decode_size_to_lsb(char *buffer)
{
    long size = 0;
    for (int i = 0; i < 32; i++)
    {
        size |= ((buffer[i] & 1) << (31 - i));
    }
    return size;
}

// ------------------ Decode magic string ------------------
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("ERROR: Cannot read magic string\n");
            return d_failure;
        }
        decInfo->magic_string[i] = decode_byte_to_lsb(buffer);
    }
    decInfo->magic_string[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(decInfo->magic_string, MAGIC_STRING) == 0)
    {
        return d_success;
    }
    else
    {
        return d_failure;
    }
}

// ------------------ Decode secret file extension size ------------------
Status decode_secret_file_extn_size(int *extn_size, DecodeInfo *decInfo)
{
    char buffer[32];
    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        printf("ERROR: Cannot read extension size\n");
        return d_failure;
    }

    *extn_size = (int)decode_size_to_lsb(buffer);
    return d_success;
}

// ------------------ Decode secret file extension ------------------
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    decInfo->extn_secret_file = malloc(decInfo->extn_size + 1);
    if (!decInfo->extn_secret_file)
    {
        printf("ERROR: Memory allocation failed for extension\n");
        return d_failure;
    }

    char buffer[8];
    for (int i = 0; i < decInfo->extn_size; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("ERROR: Cannot read extension bytes\n");
            free(decInfo->extn_secret_file);
            return d_failure;
        }
        decInfo->extn_secret_file[i] = decode_byte_to_lsb(buffer);
    }
    decInfo->extn_secret_file[decInfo->extn_size] = '\0';
    return d_success;
}

// ------------------ Decode secret file size ------------------
Status decode_secret_file_size(long *secret_file_size, DecodeInfo *decInfo)
{
    char buffer[32];
    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        printf("ERROR: Cannot read secret file size\n");
        return d_failure;
    }

    *secret_file_size = decode_size_to_lsb(buffer);
    decInfo->file_size = *secret_file_size; // store for later
    return d_success;
}

// ------------------ Decode secret file data ------------------
Status decode_secret_file_data(long secret_file_size, DecodeInfo *decInfo)
{
    char buffer[8];
    for (long i = 0; i < secret_file_size; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("ERROR: Cannot read secret file data\n");
            return d_failure;
        }
        char byte = decode_byte_to_lsb(buffer);
        if (fputc(byte, decInfo->fptr_secret) == EOF)
        {
            printf("ERROR: Cannot write secret file data\n");
            return d_failure;
        }
    }
    return d_success;
}

// ------------------ Main decoding routine ------------------
Status do_decoding(DecodeInfo *decInfo)
{
    if (openfiles(decInfo) != e_success)
        return d_failure;

    printf("INFO: Files are opened successfully\n");

    skip_header(decInfo->fptr_stego_image);

    if (decode_magic_string(decInfo) != d_success)
    {
        printf("ERROR: Magic string not found\n");
        return d_failure;
    }
    printf("INFO: Magic string decoded successfully\n");

    if (decode_secret_file_extn_size(&decInfo->extn_size, decInfo) != d_success)
        return d_failure;
    printf("INFO: Secret file extension size decoded: %d\n", decInfo->extn_size);

    if (decode_secret_file_extn(decInfo) != d_success)
        return d_failure;
    printf("INFO: Secret file extension decoded: %s\n", decInfo->extn_secret_file);

    // Construct output file name
    char output_file[256];
    strcpy(output_file, decInfo->secret_fname);
    strcat(output_file, decInfo->extn_secret_file);

    decInfo->fptr_secret = fopen(output_file, "w");
    if (!decInfo->fptr_secret)
    {
        printf("ERROR: Cannot create output file: %s\n", output_file);
        return d_failure;
    }
    printf("INFO: Secret file will be saved as: %s\n", output_file);

    long secret_file_size;
    if (decode_secret_file_size(&secret_file_size, decInfo) != d_success)
        return d_failure;
    printf("INFO: Secret file size decoded: %ld bytes\n", secret_file_size);

    if (decode_secret_file_data(secret_file_size, decInfo) != d_success)
        return d_failure;

    printf("INFO: Secret file data decoded successfully\n");

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_secret);
    return d_success;
}
