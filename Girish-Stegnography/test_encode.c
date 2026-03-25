#include <stdio.h>
#include "encode.h"
#include <string.h>
#include "types.h"
#include "decode.h"
//check operation type
OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e") == 0)
        return e_encode;
    else if(strcmp(argv[1],"-d") == 0)
        return e_decode;
    else
        return e_unsupported;

} 
int main(int argc,char *argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decoInfo; 
    if(argc<2)
    {
        printf("Error : Give correct arguments\n");
        return 0;
    }
    int ret = check_operation_type(argv);
    if(ret == 0)
    {
        if(argc>=4)
        {if(read_and_validate_encode_args(argv, &encInfo) == e_success)
           { printf("INFO : ## Encoding Procedure Started ##\n");
             do_encoding(&encInfo);}
        else{
            printf("INFO : Please check arguments again !\n");
            return 0;
        }}
        else{
            printf("INFO : Given arguments are not sufficient ,Try Again!");
            return 0;
        }}
    else if(ret == 1)
    {
        if(argc >= 3)
    {
        {if(read_and_validate_decode_args(argv, &decoInfo) == e_success)
        {
            printf("INFO : ## Decoding Procedure Started ##\n");
            do_decoding(&decoInfo);
        }
        else{
            printf("INFO : Please check arguments again\n");
        }}}
        else{
            printf("INFO : check arguments again\n");
        }
    }
    else
    return 0; //error mess
}
