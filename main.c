#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

OperationType check_operation_type(char *argv)
{
    if (strcmp(argv, "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv, "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

int main(int argc, char *argv[])
{
    EncodeInfo encoInfo;
    DecodeInfo decInfo;

    if (argc < 2)
    {
        printf("INFO  :  Please pass valid arguments.\n");
        printf("INFO  :  Encoding - minimum 4 arguments, 5th optional.\n");
        printf("INFO  :  Decoding - minimum 3 arguments, 4th optional.\n");
        return 1;
    }

    OperationType res = check_operation_type(argv[1]);

    if (res == e_encode)
    {
        if (argc < 4)
        {
            printf("ERROR: Encoding requires at least 4 arguments.\n");
            printf("INFO  :  Usage: %s -e <source_image> <secret_file> <stego_image_optional>\n", argv[0]);
            return 1;
        }

        // Source image and secret file
        encoInfo.src_image_fname = argv[2];
        encoInfo.secret_fname = argv[3];

        // Optional stego image file
        if (argc >= 5)
        {
            encoInfo.stego_image_fname = argv[4];
            printf("INFO : Optional stego image provided: %s\n", encoInfo.stego_image_fname);
        }
        else
        {
            encoInfo.stego_image_fname = "stego.bmp"; // default
            printf("INFO : Output file not mentioned, using default: stego.bmp\n");
        }

        printf("INFO  :  Selected Encoding , Encoding Started\n");

        if (read_and_validate_encode_args(argc, argv, &encoInfo) == e_success)
        {
            printf("INFO  :  Read and validate completed successfully for Encoding\n");

            if (do_encoding(&encoInfo) == e_success)
            {
                printf("..........................................\n");
                printf("INFO  :  Encoding Completed successfully\n");
                printf("..........................................\n");
            }
            else
            {
                printf("ERROR: Encoding failed\n");
            }
        }
        else
        {
            printf("ERROR: Argument validation failed for encoding\n");
        }
    }
    else if (res == e_decode)
    {
        if (argc < 3)
        {
            printf("ERROR: Decoding requires at least 3 arguments.\n");
            printf("INFO  :  Usage: %s -d <stego_image> [output_file_optional]\n", argv[0]);
            return 1;
        }

        // Stego image
        decInfo.stego_image_fname = argv[2];

        // Optional output secret file
        if (argc >= 4)
        {
            decInfo.secret_fname = argv[3];
            printf("INFO : Optional output file provided: %s\n", decInfo.secret_fname);
        }
        else
        {
            decInfo.secret_fname = "decoded"; 
            printf("INFO : Output file not mentioned, using default: decoded\n");
        }

        printf("INFO  :  Selected Decoding , Decoding Started\n");

        if (read_and_validate_decode_args(argc, argv, &decInfo) == d_success)
        {
            printf("INFO  :  Read and validate completed successfully for Decoding\n");

            if (do_decoding(&decInfo) == d_success)
            {
                printf("..........................................\n");
                printf("INFO  :  Decoding Completed successfully\n");
                printf("..........................................\n");
            }
            else
            {
                printf("ERROR: Decoding failed\n");
            }
        }
        else
        {
            printf("ERROR: Argument validation failed for decoding\n");
        }
    }
    else
    {
        printf("ERROR: Unsupported operation type\n");
        return e_failure;
    }

    return 0;
}
