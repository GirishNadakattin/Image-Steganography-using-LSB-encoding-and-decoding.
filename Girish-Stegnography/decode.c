#include <stdio.h>
#include "decode.h"
#include "types.h"
#include "common.h"
#include <string.h>

// Validate command-line arguments for decoding
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Check that filename doesn’t start with a dot
    if (argv[2][0] != '.')
    {
        // Ensure the file has a .bmp extension
        if (strstr(argv[2], ".bmp"))
        {
            decInfo->output_image_fname = argv[2]; // Store source image filename
        }
        else
        {
            return e_failure; // Not a .bmp file
        }
    }
    else
    {
        return e_failure; // Invalid filename
    }

    // Check if user provided output filename
    if (argv[3] != NULL)
    {
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        decInfo->output_fname[0] = '\0'; // Empty string if not provided
    }

    return e_success;
}

// Open required files for decoding
Status open_decode_files(DecodeInfo *decInfo)
{
    printf("INFO : Opening required Files\n");

    // Open the stego (encoded) BMP file
    decInfo->fptr_op_image = fopen(decInfo->output_image_fname, "r");
    if (decInfo->fptr_op_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->output_fname);
        return e_failure;
    }

    printf("INFO : Opened Beautiful.bmp\n");
    return e_success;
}

// Skip BMP header (first 54 bytes)
Status skip_bmp_header(FILE *fptr_op_image)
{
    fseek(fptr_op_image, 54, SEEK_SET);
    return e_success;
}

// Decode one byte from 8 LSB bits
Status decode_lsb_from_byte(char *data, char *Arr)
{
    char decodebit = 0;
 
    if (Arr == NULL || data == NULL)
    {
        printf("NULL Parameters passed to decode byte to lsb\n");
        return e_success;
    }

    // Reconstruct byte from 8 bits
    for (int i = 0; i < 8; i++)
    {
        decodebit = decodebit << 1;
        decodebit = decodebit | (Arr[i] & 1);
    }

    *data = decodebit;
    return e_success;
}

// Decode 4-byte integer from 32 bits
Status decode_int_from_lsb(int *value, char *arr)
{
    if (arr == NULL)
    {
        printf("Null parametes Passed\n");
        return e_failure;
    }

    int data = 0;

    for (int i = 0; i < 32; i++)
    {
        data = data << 1;
        data = data | (arr[i] & 1);
    }

    *value = data;
    return e_success;
}

// Decode the magic string
Status decode_magic_string(char *magic_string, DecodeInfo *decInfo)
{
    char arr[8];
    char decodebit;
    char decodestr[20];

    printf("INFO : Decoding magic String Signature\n");

    for (int i = 0; i < strlen(magic_string); i++)
    {
        fread(arr, 1, 8, decInfo->fptr_op_image);
        if (decode_lsb_from_byte(&decodebit, arr) == e_success)
        {
            decodestr[i] = decodebit;
        }
        else
        {
            return e_failure;
        }
    }

    decodestr[strlen(MAGIC_STRING)] = '\0';
    printf("INFO : Done\n");
    return e_success;
}

// Decode extension size of the secret file
Status decode_secret_file_extn_size(int size, DecodeInfo *decInfo)
{
    char arr[32];
    int filesize = 0;

    printf("INFO : Decoding secret file extension size\n");

    if (decInfo->fptr_op_image == NULL)
    {
        printf("NUll parameters passed in decode secret file extension size\n");
        return e_failure;
    }

    fread(arr, 1, 32, decInfo->fptr_op_image);

    if (decode_int_from_lsb(&filesize, arr) == e_success)
    {
        decInfo->extn_size = filesize;
        printf("INFO : Done\n");
        return e_success;
    }
    else
    {
        printf("INFO : Decoding secret file extension size failed\n");
        return e_failure;
    }
}

// Decode the actual file extension (like .txt, .c, etc.)
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo)
{
    char arr[8];
    char extn;

    printf("INFO : Decoding Output File Extension\n");

    for (int i = 0; i < decInfo->extn_size; i++)
    {
        fread(arr, 1, 8, decInfo->fptr_op_image);
        if (decode_lsb_from_byte(&extn, arr) == e_success)
        {
            decInfo->extn_secret_file[i] = extn;
        }
        else
        {
            printf("Error while decoding extension of secret file\n");
            return e_failure;
        }
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';
    printf("INFO : Done\n");
    return e_success;
}

// Decode size of the secret file data
Status decode_secret_file_size(long file_size, DecodeInfo *decInfo)
{
    char arr[32];
    uint size = 0;

    printf("INFO : Decoding secret file size.\n");
    fread(arr, 1, 32, decInfo->fptr_op_image);

    if (decode_int_from_lsb(&size, arr) == e_success)
    {
        printf("INFO : Done\n");
        decInfo->size_secret_file = size;
        return e_success;
    }
    else
    {
        printf("Error : Unable to decode the secret file size\n");
        return e_failure;
    }
}

// Decode the actual secret data and write to output file
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;
    char Arr[8];

    printf("INFO : Decoding secret file Data.\n");

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(Arr, 1, 8, decInfo->fptr_op_image);
        if (decode_lsb_from_byte(&ch, Arr) == e_success)
        {
            fwrite(&ch, 1, 1, decInfo->fptr_output);
        }
        else
        {
            printf("Error : Decoding secret data failed\n");
            return e_failure;
        }
    }

    printf("INFO : Done\n");
    return e_success;
}

// Main decoding workflow
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) == e_success)
    {
        if (skip_bmp_header(decInfo->fptr_op_image) == e_success)
        {
            if (decode_magic_string(MAGIC_STRING, decInfo) == e_success)
            {
                if (decode_secret_file_extn_size(MAX_FILE_SUFFIX, decInfo) == e_success)
                {
                    if (decode_secret_file_extn(decInfo->extn_secret_file, decInfo) == e_success)
                    {
                        if (decode_secret_file_size(decInfo->size_secret_file, decInfo) == e_success)
                        {
                            // If user didn’t provide output filename, use default
                            if (strlen(decInfo->output_fname) == 0)
                            {
                                printf("INFO : Output File not mentioned. Creating Decoded_secret.txt as default\n");
                                strcpy(decInfo->output_fname, "Decoded_secret");
                                strcat(decInfo->output_fname, decInfo->extn_secret_file);
                            }

                            // Create output file
                            decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
                            printf("INFO : Openend %s\n", decInfo->output_fname);

                            if (decInfo->fptr_output == NULL)
                            {
                                perror("fopen");
                                fprintf(stderr, "Error: Unable to create output file %s\n", decInfo->output_fname);
                                return e_failure;
                            }

                            // Decode file data
                            if (decode_secret_file_data(decInfo) == e_success)
                            {
                                printf("INFO : ## Decoding Done Successfully ##\n");

                                // Close all opened files
                                fclose(decInfo->fptr_op_image);
                                fclose(decInfo->fptr_output);
                            }
                        }
                    }
                }
            }
        }
    }
}
