#include "ddrmc_init.h"

/**************************************DDR3 DDRMC TMG**************************************/

#define DDRMC_DDR3_PORT0_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT0_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT0_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT1_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT1_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT1_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT2_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT2_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT2_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT3_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT3_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT3_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT4_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT4_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT4_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT5_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT5_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT5_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT6_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT6_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT6_CFG2_DATA		0x00000000
#define DDRMC_DDR3_PORT7_CFG0_DATA		0x01000202
#define DDRMC_DDR3_PORT7_CFG1_DATA		0x00000000
#define DDRMC_DDR3_PORT7_CFG2_DATA		0x00000000
#define DDRMC_DDR3_CFG0_DATA		    0x00030200
#define DDRMC_DDR3_CFG1_DATA		    0x00000108
#define DDRMC_DDR3_CFG2_DATA		    0x11301552
#define DDRMC_DDR3_CFG3_DATA		    0x00000000
#define DDRMC_DDR3_CFG4_DATA		    0x00000000
#define DDRMC_DDR3_CFG5_DATA		    0x00000000
#define DDRMC_DDR3_CFG6_DATA		    0x00000000
#define DDRMC_DDR3_CFG7_DATA		    0x04000000
#define DDRMC_DDR3_CFG8_DATA		    0x00000000
#define DDRMC_DDR3_CFG9_DATA		    0x00000800
#define DDRMC_DDR3_CFG10_DATA		    0x00000000
#define DDRMC_DDR3_CFG11_DATA		    0x0000c0c0
#define DDRMC_DDR3_CFG12_DATA		    0x00003030
#define DDRMC_DDR3_CFG13_DATA		    0x00000000
#define DDRMC_DDR3_CFG14_DATA		    0x00000000
#define DDRMC_DDR3_CFG15_DATA		    0x0f000040
#define DDRMC_DDR3_CFG16_DATA		    0x00ff0000
#define DDRMC_DDR3_CFG17_DATA		    0xffffffff
#define DDRMC_DDR3_CFG18_DATA		    0xffffffff
#define DDRMC_DDR3_CFG19_DATA		    0x00000000
#define DDRMC_DDR3_CFG21_DATA		    0x00c90000
#define DDRMC_DDR3_CFG22_DATA		    0x0000f800
#define DDRMC_DDR3_CFG23_DATA		    0x3c383c38
#define DDRMC_DDR3_CFG24_DATA		    0x3c3c3c3c
#define DDRMC_DDR3_CFG25_DATA		    0x00000000
#define DDRMC_DDR3_CFG26_DATA		    0x00000000
#define DDRMC_DDR3_CFG27_DATA		    0x00000000
#define DDRMC_DDR3_CFG28_DATA		    0x00000000
#define DDRMC_DDR3_CFG29_DATA		    0x00000000
#define DDRMC_DDR3_CFG30_DATA           0x00000000
#define DDRMC_DDR3_CFG31_DATA           0x00000000
#define DDRMC_DDR3_CFG32_DATA           0x00000000
#define DDRMC_DDR3_CFG33_DATA           0x00000000
#define DDRMC_DDR3_CFG34_DATA           0x00000000
#define DDRMC_DDR3_CFG35_DATA           0x00000000

#define DDRMC_DDR3_TMG0_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG1_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG2_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG3_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG4_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG5_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG6_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG7_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG8_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG9_F0_DATA		    0x00000000
#define DDRMC_DDR3_TMG10_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG11_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG12_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG13_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG14_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG15_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG16_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG17_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG18_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG19_F0_DATA		0x00000000
#define DDRMC_DDR3_TMG20_F0_DATA		0x00000000






////////////////////////////////////////////////////////////////////////

//266
//{{{
    #define      D_DDRMC_DDR3_TMG0_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG1_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG2_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG3_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG4_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG5_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG6_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG7_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG8_266        0x00000000         
    #define      D_DDRMC_DDR3_TMG9_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG10_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG11_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG12_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG13_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG14_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG15_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG16_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG17_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG18_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG19_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG20_266        0x00000000         
    #define     D_DDRMC_DDR3_TMG24_266        0x00000000
    #define     D_DDRMC_DDR3_TMG25_266        0x00000000
    #define     D_DDRMC_DDR3_TMG26_266        0x00000000
    #define     D_DDRMC_DDR3_TMG27_266        0x00000000
    #define     D_DDRMC_DDR3_TMG28_266        0x00000000
    #define     D_DDRMC_DDR3_TMG29_266        0x00000000
    #define     D_DDRMC_DDR3_TMG30_266        0x00000000
    #define     D_DDRMC_DDR3_TMG31_266        0x00000000
//}}}

//400
//{{{
    #define      D_DDRMC_DDR3_TMG0_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG1_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG2_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG3_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG4_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG5_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG6_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG7_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG8_400        0x00000000         
    #define      D_DDRMC_DDR3_TMG9_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG10_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG11_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG12_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG13_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG14_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG15_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG16_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG17_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG18_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG19_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG20_400        0x00000000         
    #define     D_DDRMC_DDR3_TMG24_400        0x00000000
    #define     D_DDRMC_DDR3_TMG25_400        0x00000000
    #define     D_DDRMC_DDR3_TMG26_400        0x00000000
    #define     D_DDRMC_DDR3_TMG27_400        0x00000000
    #define     D_DDRMC_DDR3_TMG28_400        0x00000000
    #define     D_DDRMC_DDR3_TMG29_400        0x00000000
    #define     D_DDRMC_DDR3_TMG30_400        0x00000000
    #define     D_DDRMC_DDR3_TMG31_400        0x00000000
//}}}

//533
//{{{
    #define      D_DDRMC_DDR3_TMG0_533        0x00040004  //t_rp             t_rpab                          
    #define      D_DDRMC_DDR3_TMG1_533        0x00040904  //t_rtp    t_mrd   t_wr       t_rcd                
    #define      D_DDRMC_DDR3_TMG2_533        0x00030205  //t_rtw            t_cke      t_xp                 
    #define      D_DDRMC_DDR3_TMG3_533        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs             
    #define      D_DDRMC_DDR3_TMG4_533        0x00050202  //t_wtr_cs t_wtr   t_rrd      t_ccd                
    #define      D_DDRMC_DDR3_TMG5_533        0x00070203  //t_wtr_l          t_rrd_l    t_ccd_l              
    #define      D_DDRMC_DDR3_TMG6_533        0x0000005E  //t_rfcpb          t_rfc                           
    #define      D_DDRMC_DDR3_TMG7_533        0x00000060  //t_ccdmw          t_xsr                           
    #define      D_DDRMC_DDR3_TMG8_533        0x04040204  //t_cksrx  t_cksre t_ppd      t_escke              
    #define      D_DDRMC_DDR3_TMG9_533        0x02B00E09  //t_fc     t_faw              t_ras                
    #define     D_DDRMC_DDR3_TMG10_533        0x00000126  //t_dllk                                           
    #define     D_DDRMC_DDR3_TMG11_533        0x02020101  //dqs_oe   data_oe wdm_lat    wdata_lat            
    #define     D_DDRMC_DDR3_TMG12_533        0x00000003  //                 data_ie_x8 data_ie_x16          
    #define     D_DDRMC_DDR3_TMG13_533        0x00000000         
    #define     D_DDRMC_DDR3_TMG14_533        0x00000000         
    #define     D_DDRMC_DDR3_TMG15_533        0x0001f000         
    #define     D_DDRMC_DDR3_TMG16_533        0x00010000         
    #define     D_DDRMC_DDR3_TMG17_533        0x00000400         
    #define     D_DDRMC_DDR3_TMG18_533        0x00001000         
    #define     D_DDRMC_DDR3_TMG19_533        0x00000000         
    #define     D_DDRMC_DDR3_TMG20_533        0x00000022
    #define     D_DDRMC_DDR3_TMG24_533        0x00000000
    #define     D_DDRMC_DDR3_TMG25_533        0x00000000
    #define     D_DDRMC_DDR3_TMG26_533        0x00000000
    #define     D_DDRMC_DDR3_TMG27_533        0x00000000
    #define     D_DDRMC_DDR3_TMG28_533        0x00000000
    #define     D_DDRMC_DDR3_TMG29_533        0x00000000
    #define     D_DDRMC_DDR3_TMG30_533        0x00000000
    #define     D_DDRMC_DDR3_TMG31_533        0x00000000         
//}}}

//667
//{{{
    #define      D_DDRMC_DDR3_TMG0_667        0x00060006  //t_rp             t_rpab                         
    #define      D_DDRMC_DDR3_TMG1_667        0x01060B06  //t_rtp    t_mrd   t_wr       t_rcd               
    #define      D_DDRMC_DDR3_TMG2_667        0x00040305  //t_rtw            t_cke      t_xp                
    #define      D_DDRMC_DDR3_TMG3_667        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs            
    #define      D_DDRMC_DDR3_TMG4_667        0x00060202  //t_wtr_cs t_wtr   t_rrd      t_ccd               
    #define      D_DDRMC_DDR3_TMG5_667        0x00080303  //t_wtr_l          t_rrd_l    t_ccd_l             
    #define      D_DDRMC_DDR3_TMG6_667        0x00000075  //t_rfcpb          t_rfc                          
    #define      D_DDRMC_DDR3_TMG7_667        0x00000079  //t_ccdmw          t_xsr                          
    #define      D_DDRMC_DDR3_TMG8_667        0x06060206  //t_cksrx  t_cksre t_ppd      t_escke             
    #define      D_DDRMC_DDR3_TMG9_667        0x03600E0B  //t_fc     t_faw              t_ras               
    #define     D_DDRMC_DDR3_TMG10_667        0x00000126  //t_dllk                                          
    #define     D_DDRMC_DDR3_TMG11_667        0x02020101  //dqs_oe   data_oe wdm_lat    wdata_lat           
    #define     D_DDRMC_DDR3_TMG12_667        0x00E00004  //                 data_ie_x8 data_ie_x16         
    #define     D_DDRMC_DDR3_TMG13_667        0x00000000        
    #define     D_DDRMC_DDR3_TMG14_667        0x00000000        
    #define     D_DDRMC_DDR3_TMG15_667        0x0001f000        
    #define     D_DDRMC_DDR3_TMG16_667        0x00010000        
    #define     D_DDRMC_DDR3_TMG17_667        0x00000400        
    #define     D_DDRMC_DDR3_TMG18_667        0x00001000        
    #define     D_DDRMC_DDR3_TMG19_667        0x00000000        
    #define     D_DDRMC_DDR3_TMG20_667        0x00000022
    #define     D_DDRMC_DDR3_TMG24_667        0x00000000
    #define     D_DDRMC_DDR3_TMG25_667        0x00000000
    #define     D_DDRMC_DDR3_TMG26_667        0x00000000
    #define     D_DDRMC_DDR3_TMG27_667        0x00000000
    #define     D_DDRMC_DDR3_TMG28_667        0x00000000
    #define     D_DDRMC_DDR3_TMG29_667        0x00000000
    #define     D_DDRMC_DDR3_TMG30_667        0x00000000
    #define     D_DDRMC_DDR3_TMG31_667        0x00000000
        
//}}}

//800
//{{{
    #define     DDRMC_DDR3_800_MR0	          0x0d70      //CL=11 WR=12
    #define     DDRMC_DDR3_800_MR1	          0x0000
    #define     DDRMC_DDR3_800_MR2		      0x0018      //CWL=8
    #define     DDRMC_DDR3_800_MR3	          0x0000
    #define     D_DDRMC_DDR3_TMG0_800         0x00070006  //t_rp             t_rpab
    #define     D_DDRMC_DDR3_TMG1_800         0x00080c06  //t_rtp    t_mrd   t_wr       t_rcd
    #define     D_DDRMC_DDR3_TMG2_800         0x00030808  //t_rtw            t_cke      t_xp
    #define     D_DDRMC_DDR3_TMG3_800         0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs
    #define     D_DDRMC_DDR3_TMG4_800         0x00070202  //t_wtr_cs t_wtr   t_rrd      t_ccd
    #define     D_DDRMC_DDR3_TMG5_800         0x00070202  //t_wtr_l          t_rrd_l    t_ccd_l
    #define     D_DDRMC_DDR3_TMG6_800         0x0000008c  //t_rfcpb          t_rfc
    #define     D_DDRMC_DDR3_TMG7_800         0x00000090  //t_ccdmw          t_xsr
    #define     D_DDRMC_DDR3_TMG8_800         0x05030203  //t_cksrx  t_cksre t_ppd      t_escke
    #define     D_DDRMC_DDR3_TMG9_800         0x00000e0d  //t_fc     t_faw              t_ras
    #define     D_DDRMC_DDR3_TMG10_800        0x00000100  //t_dllk
    #define     D_DDRMC_DDR3_TMG11_800        0x03030202  //dqs_oe   data_oe wdm_lat    wdata_lat
#ifdef D_PSRAM_AP
    #define     D_DDRMC_DDR3_TMG12_800        0x00e00006  //dm_out_half_dly data_oe_half_dly data_half_dly                 data_ie_x8 data_ie_x16
#else
    #define     D_DDRMC_DDR3_TMG12_800        0x00000004  //                 data_ie_x8 data_ie_x16
#endif
    #define     D_DDRMC_DDR3_TMG13_800        0x00000000
    #define     D_DDRMC_DDR3_TMG14_800        0x00000000
#ifdef D_PSRAM_AP
    #define     D_DDRMC_DDR3_TMG15_800        0x0001f000
#else
    #define     D_DDRMC_DDR3_TMG15_800        0x00000000
#endif
    #define     D_DDRMC_DDR3_TMG16_800        0x00010000
    #define     D_DDRMC_DDR3_TMG17_800        0x00000400
    #define     D_DDRMC_DDR3_TMG18_800        0x00001000
    #define     D_DDRMC_DDR3_TMG19_800        0x00000000
    #define     D_DDRMC_DDR3_TMG20_800        0x00000022
    #define     D_DDRMC_DDR3_TMG24_800        0x00000000
    #define     D_DDRMC_DDR3_TMG25_800        0x00000000
    #define     D_DDRMC_DDR3_TMG26_800        0x00000000
    #define     D_DDRMC_DDR3_TMG27_800        0x00000000
    #define     D_DDRMC_DDR3_TMG28_800        0x00000000
    #define     D_DDRMC_DDR3_TMG29_800        0x00000000
    #define     D_DDRMC_DDR3_TMG30_800        0x00000000
    #define     D_DDRMC_DDR3_TMG31_800        0x00000000

//}}}

//933
//{{{
    #define      D_DDRMC_DDR3_TMG0_933        0x00070007   //t_rp             t_rpab                       
    #define      D_DDRMC_DDR3_TMG1_933        0x02070D07   //t_rtp    t_mrd   t_wr       t_rcd              
    #define      D_DDRMC_DDR3_TMG2_933        0x00040406   //t_rtw            t_cke      t_xp               
    #define      D_DDRMC_DDR3_TMG3_933        0x00010000   //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define      D_DDRMC_DDR3_TMG4_933        0x00080302   //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define      D_DDRMC_DDR3_TMG5_933        0x00080303   //t_wtr_l          t_rrd_l    t_ccd_l            
    #define      D_DDRMC_DDR3_TMG6_933        0x000000A4   //t_rfcpb          t_rfc                         
    #define      D_DDRMC_DDR3_TMG7_933        0x000000A8   //t_ccdmw          t_xsr                         
    #define      D_DDRMC_DDR3_TMG8_933        0x07070207   //t_cksrx  t_cksre t_ppd      t_escke            
    #define      D_DDRMC_DDR3_TMG9_933        0x04B00E0F   //t_fc     t_faw              t_ras              
    #define     D_DDRMC_DDR3_TMG10_933        0x00000126   //t_dllk                                         
    #define     D_DDRMC_DDR3_TMG11_933        0x03030202   //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define     D_DDRMC_DDR3_TMG12_933        0x00E00005   //                 data_ie_x8 data_ie_x16        
    #define     D_DDRMC_DDR3_TMG13_933        0x00000000        
    #define     D_DDRMC_DDR3_TMG14_933        0x00000000        
    #define     D_DDRMC_DDR3_TMG15_933        0x0001f000        
    #define     D_DDRMC_DDR3_TMG16_933        0x00010000        
    #define     D_DDRMC_DDR3_TMG17_933        0x00000400        
    #define     D_DDRMC_DDR3_TMG18_933        0x00001000        
    #define     D_DDRMC_DDR3_TMG19_933        0x00000000        
    #define     D_DDRMC_DDR3_TMG20_933        0x00000022
    #define     D_DDRMC_DDR3_TMG24_933        0x00000000
    #define     D_DDRMC_DDR3_TMG25_933        0x00000000
    #define     D_DDRMC_DDR3_TMG26_933        0x00000000
    #define     D_DDRMC_DDR3_TMG27_933        0x00000000
    #define     D_DDRMC_DDR3_TMG28_933        0x00000000
    #define     D_DDRMC_DDR3_TMG29_933        0x00000000
    #define     D_DDRMC_DDR3_TMG30_933        0x00000000
    #define     D_DDRMC_DDR3_TMG31_933        0x00000000        
//}}}

//1066
//{{{
    #define     DDRMC_DDR3_1066_MR0	          0x0124      //CL=14 WR=16
    #define     DDRMC_DDR3_1066_MR1	          0x0000
    #define     DDRMC_DDR3_1066_MR2		      0x0028      //CWL=10
    #define     DDRMC_DDR3_1066_MR3	          0x0000
    #define     D_DDRMC_DDR3_TMG0_1066        0x00080008       
    #define     D_DDRMC_DDR3_TMG1_1066        0x02081108       
    #define     D_DDRMC_DDR3_TMG2_1066        0x00040406       
    #define     D_DDRMC_DDR3_TMG3_1066        0x00010000       
    #define     D_DDRMC_DDR3_TMG4_1066        0x00090302       
    #define     D_DDRMC_DDR3_TMG5_1066        0x00090302       
    #define     D_DDRMC_DDR3_TMG6_1066        0x0000008c       
    #define     D_DDRMC_DDR3_TMG7_1066        0x000000BB       
    #define     D_DDRMC_DDR3_TMG8_1066        0x08080208       
    #define     D_DDRMC_DDR3_TMG9_1066        0x00001012       
    #define    D_DDRMC_DDR3_TMG10_1066        0x00000126       
    #define    D_DDRMC_DDR3_TMG11_1066        0x04040303       
    #define    D_DDRMC_DDR3_TMG12_1066        0x00000006       
    #define    D_DDRMC_DDR3_TMG13_1066        0x00000000       
    #define    D_DDRMC_DDR3_TMG14_1066        0x00000000       
    #define    D_DDRMC_DDR3_TMG15_1066        0x00000000       
    #define    D_DDRMC_DDR3_TMG16_1066        0x00010000       
    #define    D_DDRMC_DDR3_TMG17_1066        0x00000400       
    #define    D_DDRMC_DDR3_TMG18_1066        0x00001000       
    #define    D_DDRMC_DDR3_TMG19_1066        0x00000000       
    #define    D_DDRMC_DDR3_TMG20_1066        0x00000022
    #define    D_DDRMC_DDR3_TMG24_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG25_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG26_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG27_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG28_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG29_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG30_1066        0x00000000
    #define    D_DDRMC_DDR3_TMG31_1066        0x00000000        
//}}}

//1200
//{{{
    #define     D_DDRMC_DDR3_TMG0_1200        0x00090008  //t_rp             t_rpab                        
    #define     D_DDRMC_DDR3_TMG1_1200        0x03051009  //t_rtp    t_mrd   t_wr       t_rcd              
    #define     D_DDRMC_DDR3_TMG2_1200        0x00050507  //t_rtw            t_cke      t_xp               
    #define     D_DDRMC_DDR3_TMG3_1200        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define     D_DDRMC_DDR3_TMG4_1200        0x00090302  //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define     D_DDRMC_DDR3_TMG5_1200        0x000D0403  //t_wtr_l          t_rrd_l    t_ccd_l            
    #define     D_DDRMC_DDR3_TMG6_1200        0x000000D2  //t_rfcpb          t_rfc                         
    #define     D_DDRMC_DDR3_TMG7_1200        0x000000D8  //t_ccdmw          t_xsr                         
    #define     D_DDRMC_DDR3_TMG8_1200        0x09090209  //t_cksrx  t_cksre t_ppd      t_escke            
    #define     D_DDRMC_DDR3_TMG9_1200        0x06001214  //t_fc     t_faw              t_ras              
    #define    D_DDRMC_DDR3_TMG10_1200        0x00000126  //t_dllk                                         
    #define    D_DDRMC_DDR3_TMG11_1200        0x05050404  //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define    D_DDRMC_DDR3_TMG12_1200        0x00000007  //                 data_ie_x8 data_ie_x16        
    #define    D_DDRMC_DDR3_TMG13_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG14_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG15_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG16_1200        0x07010000
    #define    D_DDRMC_DDR3_TMG17_1200        0x000fff00
    #define    D_DDRMC_DDR3_TMG18_1200        0x0003ff00
    #define    D_DDRMC_DDR3_TMG19_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG20_1200        0x00000022
    #define    D_DDRMC_DDR3_TMG24_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG25_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG26_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG27_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG28_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG29_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG30_1200        0x00000000
    #define    D_DDRMC_DDR3_TMG31_1200        0x00000000
//}}}

//1333
//{{{
    #define     D_DDRMC_DDR3_TMG0_1333        0x000A000A  //t_rp             t_rpab                        
    #define     D_DDRMC_DDR3_TMG1_1333        0x030B120A  //t_rtp    t_mrd   t_wr       t_rcd              
    #define     D_DDRMC_DDR3_TMG2_1333        0x00060507  //t_rtw            t_cke      t_xp               
    #define     D_DDRMC_DDR3_TMG3_1333        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define     D_DDRMC_DDR3_TMG4_1333        0x000A0402  //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define     D_DDRMC_DDR3_TMG5_1333        0x000F0504  //t_wtr_l          t_rrd_l    t_ccd_l            
    #define     D_DDRMC_DDR3_TMG6_1333        0x000000EA  //t_rfcpb          t_rfc                         
    #define     D_DDRMC_DDR3_TMG7_1333        0x000000F0  //t_ccdmw          t_xsr                         
    #define     D_DDRMC_DDR3_TMG8_1333        0x0A0A020A  //t_cksrx  t_cksre t_ppd      t_escke            
    #define     D_DDRMC_DDR3_TMG9_1333        0x06B01416  //t_fc     t_faw              t_ras              
    #define    D_DDRMC_DDR3_TMG10_1333        0x00000126  //t_dllk                                         
    #define    D_DDRMC_DDR3_TMG11_1333        0x06060505  //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define    D_DDRMC_DDR3_TMG12_1333        0x00000008  //                 data_ie_x8 data_ie_x16        
    #define    D_DDRMC_DDR3_TMG13_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG14_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG15_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG16_1333        0x07010000
    #define    D_DDRMC_DDR3_TMG17_1333        0x000fff00
    #define    D_DDRMC_DDR3_TMG18_1333        0x0003ff00
    #define    D_DDRMC_DDR3_TMG19_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG20_1333        0x00000022
    #define    D_DDRMC_DDR3_TMG24_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG25_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG26_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG27_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG28_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG29_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG30_1333        0x00000000
    #define    D_DDRMC_DDR3_TMG31_1333        0x00000000
//}}}

//1600
//{{{
    #define     D_DDRMC_DDR3_TMG0_1600        0x000C000C  //t_rp             t_rpab                        
    #define     D_DDRMC_DDR3_TMG1_1600        0x040B150C  //t_rtp    t_mrd   t_wr       t_rcd              
    #define     D_DDRMC_DDR3_TMG2_1600        0x00060608  //t_rtw            t_cke      t_xp               
    #define     D_DDRMC_DDR3_TMG3_1600        0x00010000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define     D_DDRMC_DDR3_TMG4_1600        0x000C0402  //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define     D_DDRMC_DDR3_TMG5_1600        0x00110604  //t_wtr_l          t_rrd_l    t_ccd_l            
    #define     D_DDRMC_DDR3_TMG6_1600        0x00000118  //t_rfcpb          t_rfc                         
    #define     D_DDRMC_DDR3_TMG7_1600        0x00000120  //t_ccdmw          t_xsr                         
    #define     D_DDRMC_DDR3_TMG8_1600        0x0C0C020C  //t_cksrx  t_cksre t_ppd      t_escke            
    #define     D_DDRMC_DDR3_TMG9_1600        0x0000181A  //t_fc     t_faw              t_ras              
    #define    D_DDRMC_DDR3_TMG10_1600        0x00000126  //t_dllk                                         
    #define    D_DDRMC_DDR3_TMG11_1600        0x07070606  //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define    D_DDRMC_DDR3_TMG12_1600        0x0000000A  //                 data_ie_x8 data_ie_x16        
    #define    D_DDRMC_DDR3_TMG13_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG14_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG15_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG16_1600        0x07010000
    #define    D_DDRMC_DDR3_TMG17_1600        0x000fff00
    #define    D_DDRMC_DDR3_TMG18_1600        0x0003ff00
    #define    D_DDRMC_DDR3_TMG19_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG20_1600        0x00000022
    #define    D_DDRMC_DDR3_TMG24_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG25_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG26_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG27_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG28_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG29_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG30_1600        0x00000000
    #define    D_DDRMC_DDR3_TMG31_1600        0x00000000
//}}}

//1866
//{{{
    #define     D_DDRMC_DDR3_TMG0_1866        0x00000000  //t_rp             t_rpab                        
    #define     D_DDRMC_DDR3_TMG1_1866        0x00000000  //t_rtp    t_mrd   t_wr       t_rcd              
    #define     D_DDRMC_DDR3_TMG2_1866        0x00000000  //t_rtw            t_cke      t_xp               
    #define     D_DDRMC_DDR3_TMG3_1866        0x00000000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define     D_DDRMC_DDR3_TMG4_1866        0x00000000  //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define     D_DDRMC_DDR3_TMG5_1866        0x00000000  //t_wtr_l          t_rrd_l    t_ccd_l            
    #define     D_DDRMC_DDR3_TMG6_1866        0x00000000  //t_rfcpb          t_rfc                         
    #define     D_DDRMC_DDR3_TMG7_1866        0x00000000  //t_ccdmw          t_xsr                         
    #define     D_DDRMC_DDR3_TMG8_1866        0x00000000  //t_cksrx  t_cksre t_ppd      t_escke            
    #define     D_DDRMC_DDR3_TMG9_1866        0x00000000  //t_fc     t_faw              t_ras              
    #define    D_DDRMC_DDR3_TMG10_1866        0x00000000  //t_dllk                                         
    #define    D_DDRMC_DDR3_TMG11_1866        0x00000000  //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define    D_DDRMC_DDR3_TMG12_1866        0x00000000  //                 data_ie_x8 data_ie_x16        
    #define    D_DDRMC_DDR3_TMG13_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG14_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG15_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG16_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG17_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG18_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG19_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG20_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG24_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG25_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG26_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG27_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG28_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG29_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG30_1866        0x00000000
    #define    D_DDRMC_DDR3_TMG31_1866        0x00000000
//}}}

//2133
//{{{
    #define     D_DDRMC_DDR3_TMG0_2133        0x00000000  //t_rp             t_rpab                        
    #define     D_DDRMC_DDR3_TMG1_2133        0x00000000  //t_rtp    t_mrd   t_wr       t_rcd              
    #define     D_DDRMC_DDR3_TMG2_2133        0x00000000  //t_rtw            t_cke      t_xp               
    #define     D_DDRMC_DDR3_TMG3_2133        0x00000000  //t_wtw    t_rtr   t_wtw_cs   t_rtr_cs           
    #define     D_DDRMC_DDR3_TMG4_2133        0x00000000  //t_wtr_cs t_wtr   t_rrd      t_ccd              
    #define     D_DDRMC_DDR3_TMG5_2133        0x00000000  //t_wtr_l          t_rrd_l    t_ccd_l            
    #define     D_DDRMC_DDR3_TMG6_2133        0x00000000  //t_rfcpb          t_rfc                         
    #define     D_DDRMC_DDR3_TMG7_2133        0x00000000  //t_ccdmw          t_xsr                         
    #define     D_DDRMC_DDR3_TMG8_2133        0x00000000  //t_cksrx  t_cksre t_ppd      t_escke            
    #define     D_DDRMC_DDR3_TMG9_2133        0x00000000  //t_fc     t_faw              t_ras              
    #define    D_DDRMC_DDR3_TMG10_2133        0x00000000  //t_dllk                                         
    #define    D_DDRMC_DDR3_TMG11_2133        0x00000000  //dqs_oe   data_oe wdm_lat    wdata_lat          
    #define    D_DDRMC_DDR3_TMG12_2133        0x00000000  //                 data_ie_x8 data_ie_x16        
    #define    D_DDRMC_DDR3_TMG13_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG14_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG15_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG16_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG17_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG18_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG19_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG20_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG24_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG25_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG26_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG27_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG28_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG29_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG30_2133        0x00000000
    #define    D_DDRMC_DDR3_TMG31_2133        0x00000000
//}}}




