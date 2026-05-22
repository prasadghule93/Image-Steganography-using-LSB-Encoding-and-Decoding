#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"



typedef struct _DecodeInfo
{
    char *optional_arg;
    /* stego image */
    char *stego_image_fname;
    FILE *fptr_stego_image;

    /* output file */
    char *secret_fname;
    FILE *fptr_secret;

    /* extension info */
    int extn_size;
    char *extn_secret_file;   

    /* secret file size */
    long file_size;

    /* magic string buffer */
    char magic_string[10];

} DecodeInfo;

/* Function prototypes */
Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo);
Status do_decoding(DecodeInfo *decInfo);
Status openfiles(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);

Status decode_secret_file_extn(DecodeInfo *decInfo);
Status decode_secret_file_extn_size(int *extn_size, DecodeInfo *decInfo);
Status decode_secret_file_size(long *secret_file_size, DecodeInfo *decInfo);
Status decode_secret_file_data(long secret_file_size, DecodeInfo *decInfo);

/* helpers */
char decode_byte_to_lsb(char *buffer);
long decode_size_to_lsb(char *buffer);

#endif
