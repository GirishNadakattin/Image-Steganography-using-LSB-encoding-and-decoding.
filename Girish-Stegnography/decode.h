#ifndef DECODE_H
#define DECODE_H //It will not allow calling header file again and again

#include "types.h" // Contains user defined types

#define MAX_SECRET_BUF_SIZE 1 //1 is bcz reads one by one character and store in .secretfile
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _DecodeInfo
{
    /* Source Image info */
    char *output_image_fname;  //file name i.e 
    FILE *fptr_op_image;   //opening file
   // char image_data[MAX_IMAGE_BUF_SIZE]; use local buffer

    /* output File Info */
    char output_fname[100];
    FILE *fptr_output;
    char extn_secret_file[5];
    char secret_data[MAX_SECRET_BUF_SIZE];
    long size_secret_file;
    int extn_size;
} DecodeInfo;


/* Decoding function prototype */

/* Read and validate Encode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo); //only for encoding process

/* Perform the encoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_decode_files(DecodeInfo *decInfo);


/* Copy bmp image header */
Status skip_bmp_header(FILE *fptr_op_image);


/* Store Magic String */
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo);

Status decode_secret_file_extn_size(int size, DecodeInfo *decInfo);
/* Encode secret file extenstion */
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo);

/* Encode secret file size */
Status decode_secret_file_size(long  file_size,  DecodeInfo *decInfo);

/* Encode secret file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Encode function, which does the real encoding */
Status decode_int_from_lsb(int *size, char *image_buffer); //32 byte

/* Encode a byte into LSB of image data array */
Status decode_lsb_from_byte(char *data, char *image_buffer); //8 byte
#endif