/* Copyright (c) 2012-2013, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 and
 * only version 2 as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 */

#include "../msm_sensor.h"

#include "lc898123AXD_htc.h"
#include "lc898123AXD_Ois.h"
#include "lc898123AXD_md5.h"


static struct msm_sensor_ctrl_t *g_s_ctrl = NULL;
static struct GYRO_gpio_info *g_GYRO_info = NULL;

static int GYRO_Cali_init (struct msm_sensor_ctrl_t *s_ctrl)
{
    pr_info("[OIS_Cali]%s:E\n", __func__);

    g_GYRO_info = kzalloc(sizeof(struct GYRO_gpio_info), GFP_ATOMIC);
    g_GYRO_info->flash_rw = of_get_named_gpio((&s_ctrl->pdev->dev)->of_node,"flash_rw",0);
    pr_info("[OIS_Cali]flash_rw %d\n", g_GYRO_info->flash_rw);
	if (g_GYRO_info->flash_rw < 0) {
		pr_err("[OIS_Cali]%s:%d flash_rw rc %d\n", __func__, __LINE__, g_GYRO_info->flash_rw);
	}
    return 0;
}

int GYRO_Cali_release(void)
{
	pr_info("[OIS_Cali]%s\n", __func__);

	kfree(g_GYRO_info);

	return 0;
}

unsigned char	htc_RdStatus( unsigned char UcStBitChk )
{
	unsigned int	UlReadVal ;

	RamRead32A( CMD_READ_STATUS , &UlReadVal );
	if( UcStBitChk ){
		UlReadVal &= READ_STATUS_INI ;
	}
	if( !UlReadVal ){
		return( SUCCESS );
	}else{
		return( FAILURE );
	}
}
#define		read_FW					0x8000

unsigned char htc_GyroReCalib(struct msm_sensor_ctrl_t *s_ctrl)
{
	unsigned char	UcSndDat = 1 ;
	unsigned int	UlRcvDat;
	unsigned int	UlFctryX, UlFctryY;
	unsigned int	UlCurrX, UlCurrY;
	unsigned int	UlGofX, UlGofY ;
	stReCalib pReCalib = {0};
    g_s_ctrl = s_ctrl;
	pr_info("[OIS_Cali]%s:E\n", __func__);

/*HTC_START*/
    if (g_s_ctrl == NULL)
        return -1;
/*HTC_END*/

    GYRO_Cali_init(s_ctrl);

	RamWrite32A( CMD_CALIBRATION , 0x00000000 ) ;

	while( UcSndDat ) {
		UcSndDat = htc_RdStatus(1);
	}
	RamRead32A( CMD_CALIBRATION , &UlRcvDat ) ;
	UcSndDat = (unsigned char)(UlRcvDat >> 24);
	// Read calibration sector to buffer
	FlashNVR_ReadData_ByteA( CALIBRATION_DATA_ADDRESS, FLASH_SECTOR_BUFFER, 256	);

	GET_UINT32( UlCurrX,											GYRO_OFFSET_VALUE_X ) ;
	GET_UINT32( UlCurrY,											GYRO_OFFSET_VALUE_Y ) ;
	GET_UINT32( UlFctryX,											GYRO_OFFSET_FCTRY_X ) ;
	GET_UINT32( UlFctryY,											GYRO_OFFSET_FCTRY_Y ) ;
	if( UlFctryX == 0xFFFFFFFF )
		pReCalib.SsFctryOffX = (UlCurrX >> 16) ;
	else
		pReCalib.SsFctryOffX = (UlFctryX >> 16) ;

	if( UlFctryY == 0xFFFFFFFF )
		pReCalib.SsFctryOffY = (UlCurrY >> 16) ;
	else
		pReCalib.SsFctryOffY = (UlFctryY >> 16) ;

	RamRead32A(  GYRO_RAM_GXOFFZ , &UlGofX ) ;
	RamRead32A(  GYRO_RAM_GYOFFZ , &UlGofY ) ;

	pReCalib.SsRecalOffX = (UlGofX >> 16) ;
	pReCalib.SsRecalOffY = (UlGofY >> 16) ;
	pReCalib.SsDiffX = ((short)pReCalib.SsFctryOffX - (short)pReCalib.SsRecalOffX) > 0 ?  ((short)pReCalib.SsFctryOffX - (short)pReCalib.SsRecalOffX) : ((short)pReCalib.SsRecalOffX - (short)pReCalib.SsFctryOffX);
	pReCalib.SsDiffY = ((short)pReCalib.SsFctryOffY - (short)pReCalib.SsRecalOffY) > 0 ?  ((short)pReCalib.SsFctryOffY - (short)pReCalib.SsRecalOffY) : ((short)pReCalib.SsRecalOffY - (short)pReCalib.SsFctryOffY);
    pr_info("[OIS_Cali]%s: %u, pReCalib->SsDiffX = %d (%#x), pReCalib->SsDiffY = %d (%#x)\n", __func__, UcSndDat, pReCalib.SsDiffX, pReCalib.SsDiffX, pReCalib.SsDiffY, pReCalib.SsDiffY);

    if (UcSndDat != 0)
    {
        GYRO_Cali_release();
		return (int)UcSndDat;
	}
	else if(pReCalib.SsDiffX >= 0x1000 || pReCalib.SsDiffY >= 0x1000)
	{
        GYRO_Cali_release();
		return -1;
	}
	else
		return (int)UcSndDat;
}

short htc_WrGyroOffsetData( void )
{
	unsigned int	UlFctryX, UlFctryY;
	unsigned int	UlCurrX, UlCurrY;
	unsigned int	UlGofX, UlGofY;
	unsigned short iRetVal = 0;
    pr_info("[OIS_Cali]%s: E\n", __func__);
	RamRead32A(  GYRO_RAM_GXOFFZ , &UlGofX ) ;
	RamWrite32A( StCaliData_SiGyroOffset_X ,	UlGofX ) ;
	
	RamRead32A(  GYRO_RAM_GYOFFZ , &UlGofY ) ;
	RamWrite32A( StCaliData_SiGyroOffset_Y ,	UlGofY ) ;

	//
	// Flash update procedure
	//
	// Read calibration sector to buffer
	// Back up read calibration sector to buffer
	// Erase NVR
	iRetVal = Calibration_VerifyUpdate_PreRead();
	if( iRetVal != 0 ) return( iRetVal );

	GET_UINT32( UlCurrX,											GYRO_OFFSET_VALUE_X ) ;
	GET_UINT32( UlCurrY,											GYRO_OFFSET_VALUE_Y ) ;
	GET_UINT32( UlFctryX,											GYRO_OFFSET_FCTRY_X ) ;
	GET_UINT32( UlFctryY,											GYRO_OFFSET_FCTRY_Y ) ;
	if( UlFctryX == 0xFFFFFFFF )
		PUT_UINT32( UlCurrX,										GYRO_OFFSET_FCTRY_X	) ;

	if( UlFctryY == 0xFFFFFFFF )
		PUT_UINT32( UlCurrY,										GYRO_OFFSET_FCTRY_Y	) ;

	PUT_UINT32( UlGofX,											GYRO_OFFSET_VALUE_X	) ;
	PUT_UINT32( UlGofY,											GYRO_OFFSET_VALUE_Y	) ;


	// Flash update procedure
	iRetVal = Calibration_VerifyUpdate();

    pr_info("[OIS_Cali]%s: X  iRetVal = %d\n", __func__, iRetVal);
    GYRO_Cali_release();
	return iRetVal;
}

//********************************************************************************
// Function Name 	: Calibration_VerifyUpdate_PreRead
// Retun Value		: INT16 0:Ok, 1:CVER error, 5: WPB LOW ERROR
// Argment Value	: NON
// Explanation		: Calculation for MD5 of Flash data Function
// History			: First edition 						
//********************************************************************************
unsigned short Calibration_VerifyUpdate_PreRead( void )
{
	unsigned char UcCnt;
	unsigned short UsNum;
	unsigned int UlReadVal[4];

	// Release RESET
	FlashResetRelease();		// Reset release
	// Autoconfig
	FlashAutoConfig();
	// Flash access timing Setting
	IOWrite32A( FLASHROM_TPGS, 118 );			// TPGS Flash spec.  min. 2.5usec max. 3.15uec
	IOWrite32A( FLASHROM_TPROG , 70 );			// TPROG Flash spec.  min. 6usec max. 7.5usec
	IOWrite32A( FLASHROM_TERASES , 92 );		// TERASES Flash spec.  Flash spec.  min. 4msec max. 5msec
//--------------------------------------------------------------------------------
// 0. Read All NVR ( Backup sequence )
//--------------------------------------------------------------------------------
	IOWrite32A( FLASHROM_ADR , 0x00010000 );	// Set NVR address
//	IOWrite32A( FLASHROM_SEL , 0x07 /*All*/ );	// Flash selector
	IOWrite32A( FLASHROM_ACSCNT , (256 -1) );	// for 256 byte read count
	IOWrite32A( FLASHROM_CMD , 1 );		// Read Start
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for ( UsNum = 0; UsNum <= 0xFF; UsNum+=4 )
	{
		IORead4times32A( UlReadVal );
		for (UcCnt= 0 ; UcCnt< 4 ; UcCnt++){
			NVR0_Backup[UsNum + UcCnt]   = (unsigned char)UlReadVal[UcCnt];
			FLASH_SECTOR_BUFFER[UsNum + UcCnt]	     = (unsigned char)(UlReadVal[UcCnt]>>8);
			NVR2_Backup[UsNum + UcCnt]   = (unsigned char)(UlReadVal[UcCnt]>>16);
		}
	}
//--------------------------------------------------------------------------------
// 1. NVR Erase except NVR0
//--------------------------------------------------------------------------------
	// WP disable
	IOWrite32A( FLASHROM_WPB , 1 );							// Disable write protect
	WPBCtrl(WPB_OFF) ;										// Disable write protect
	if ( ReadWPB() != 1 ){ FlashReset(); return ( 5 );}		// WPB LOW ERROR

	IOWrite32A( FLASHROM_ADR , 0x00010000 );				// Set NVR address
	IOWrite32A( FLASHROM_SEL , 0x06 /*NVR1,2*/ );			// Flash selector
	IOWrite32A( FLASHROM_CMD , 4 );							// Sector Erase Start	
	/*5msec wait*/
	return( 0 );
}

//********************************************************************************
// Function Name 	: Reset FlashRelease
// Retun Value		: NON
// Argment Value	: NON
// Explanation		: <Flash Memory> Flash memory Active
// History			: First edition 						
//********************************************************************************
void FlashResetRelease(void)
{
	unsigned int UlReadVal;
	// Release RESET
	IORead32A( SOFTRESET	, &UlReadVal ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, (UlReadVal | 0x00000010) ) ;	// Reset release
}

//********************************************************************************
// Function Name 	: Flash auto configuration
// Retun Value		: NON
// Argment Value	: NON
// Explanation		: <Flash Memory> Initial Setting for Program & Erase
// History			: First edition 						
//********************************************************************************
void FlashAutoConfig( void )
{
	IOWrite32A( FLASHROM_WPB	, 1 );			// Disable write protect
	IOWrite32A( FLASHROM_SEL	, 7 );			// Disable write protect
	IOWrite32A( FLASHROM_ADR	, 0x00010100 );	// FLA_NVR=1, A[8]=1, A[7..0]=0x00
	IOWrite32A( FLASHROM_ACSCNT	, 7 );			// for 7 times repeat
	IOWrite32A( FLASHROM_CMD	, 7 );			// Auto configuration
}

//********************************************************************************
// Function Name 	: Calibration_VerifyUpdate
// Retun Value		: INT16 0:Ok, 1:CVER error, 5: WPB LOW ERROR
// Argment Value	: NON
// Explanation		: Calculation for MD5 of Flash data Function
// History			: First edition 						
//********************************************************************************
unsigned short Calibration_VerifyUpdate( void )
{
	unsigned char UcCnt;
	unsigned short UsNum;
	unsigned char UcNvrData[2];
	unsigned int UlReadVal[4];
    md5_context ctx;
	CRC_Reg = 0x0000ffff;
//--------------------------------------------------------------------------------
// 2. Update Calibration Code & Create Verify data
//--------------------------------------------------------------------------------
	// Update Verify Code	
	for ( UsNum = 0; UsNum <= 0xFF; UsNum++ )	
	{
		// LSB first 	
		UcNvrData[0] = NVR0_Backup[ UsNum ];	// NVR0
		UcNvrData[1] = FLASH_SECTOR_BUFFER[ UsNum ];		// NVR1	
		CRC16_main( UcNvrData, 2 );
	}
	NVR2_Backup[ 0x22 ] = (unsigned char)(CRC_Reg>>8);
	NVR2_Backup[ 0x23 ] = (unsigned char)CRC_Reg;
	md5_starts( &ctx );
	for ( UsNum = 0; UsNum <= 0xFF; UsNum++ )	
	{
		// MSB first 		
		UcNvrData[0] = FLASH_SECTOR_BUFFER[ UsNum ];		// NVR1	
		UcNvrData[1] = NVR0_Backup[ UsNum ];	// NVR0
		md5_update( &ctx, UcNvrData, 2);
	}
	md5_finish( &ctx, &(NVR2_Backup[ 0x10 ]) );
//--------------------------------------------------------------------------------
// 3. Write calibration & verify data to NVR
//--------------------------------------------------------------------------------
	// check whether sector erase function finished or not.
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_INT ) ;	
	for ( UsNum  = 0; UsNum  < 10; UsNum ++ )						// TimeOut 
	{
		RamRead32A(  CMD_IO_DAT_ACCESS, UlReadVal ) ;
		if( !(UlReadVal[0] ==  0x80) ){
			break;
		}
		WitTim( 2 );
	}
//	IOWrite32A( FLASHROM_SEL , 0x06 /*NVR1,2*/ );			// Flash selector
	IOWrite32A( FLASHROM_ACSCNT , 0 );						// should be set "0"
	IOWrite32A( FLASHROM_ADR , 0x00010000 );				// Set NVR address
	for ( UsNum = 0; UsNum <= 0x7F; UsNum++ )				// Max. 127times
	{
		IOWriteDouble32A( FLASHROM_WDAT, ((unsigned int)(NVR2_Backup[UsNum])<<16)+((unsigned int)(FLASH_SECTOR_BUFFER[UsNum])<<8),
						  FLASHROM_CMD,   2 );	
		/*20usec wait*/
	}
	IOWrite32A( FLASHROM_ADR , 0x00010000 + 0x80 );			// Set NVR address
	for ( UsNum = 0; UsNum <= 0x7F; UsNum++ )				// Max. 127times
	{
		IOWriteDouble32A( FLASHROM_WDAT, ((unsigned int)(NVR2_Backup[UsNum+0x80])<<16)+((unsigned int)(FLASH_SECTOR_BUFFER[UsNum+0x80])<<8),
					 	  FLASHROM_CMD , 2 );	
		/*20usec wait*/
	}
	IOWrite32A( FLASHROM_WPB, 0  );							// Enable write protect
	WPBCtrl(WPB_ON) ;										// Enable write protect
//--------------------------------------------------------------------------------
// 4. Read Verify 
//--------------------------------------------------------------------------------
//	IOWrite32A( FLASHROM_SEL , 0x06 /*NVR1,2*/ );			// Flash selector
	IOWrite32A( FLASHROM_ADR, 0x00010000  );				// Set NVR address
	IOWrite32A( FLASHROM_ACSCNT, (256 -1)  );				// for 256 byte read count
	IOWrite32A( FLASHROM_CMD , 1  );						// Read Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for ( UsNum = 0; UsNum <= 0xFF; UsNum+=4 )
	{
		IORead4times32A( UlReadVal )  ;
		for ( UcCnt= 0; UcCnt< 4; UcCnt++ )
		{
			if ( (unsigned char)(UlReadVal[UcCnt]  >>8  ) != FLASH_SECTOR_BUFFER[UsNum + UcCnt] ){	FlashReset();	return(-1); }
			if ( (unsigned char)(UlReadVal[UcCnt]  >>16 ) != NVR2_Backup[UsNum + UcCnt] )		 {	FlashReset();	return(-1); }
		}
	}
	// Set Flash RESET
	FlashReset();
		
	return ( 0 );
}

//********************************************************************************
// Function Name 	: [Extra E0 Command] IOWrite32A
// Retun Value		: None
// Argment Value	: IOadrs, IOdata
// Explanation		: Write data to IO area Command
// History			: First edition 						
//********************************************************************************
void IOWrite32A( unsigned int IOadrs, unsigned int IOdata )
{
#ifdef __EXTRA_E0_COMMAND__
	unsigned char UcBuf[9];
	UcBuf[0] = 0xE8;
	UcBuf[1] = (unsigned char)(IOdata >> 24);
	UcBuf[2] = (unsigned char)(IOdata >> 16);
	UcBuf[3] = (unsigned char)(IOdata >> 8);
	UcBuf[4] = (unsigned char)(IOdata >> 0);
	UcBuf[5] = (unsigned char)(IOadrs >> 16);
	UcBuf[6] = (unsigned char)(IOadrs >> 8);
	UcBuf[7] = (unsigned char)(IOadrs >> 0);
	CntWrt( UcBuf, 8 ) ;
#else
	RamWrite32A( CMD_IO_ADR_ACCESS, IOadrs ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, IOdata ) ;
#endif	
};

//********************************************************************************
// Function Name 	: [Extra E0 Command] IOWrite32A
// Retun Value		: None
// Argment Value	: IOadrs, IOdata
// Explanation		: Write data to IO area Command
// History			: First edition 						
//********************************************************************************
void IORead32A( unsigned int IOadrs, unsigned int *IOdata )
{
	RamWrite32A( CMD_IO_ADR_ACCESS, IOadrs ) ;
	RamRead32A ( CMD_IO_DAT_ACCESS, IOdata ) ;
};

//********************************************************************************
// Function Name 	: [Extra E0 Command] IORead4times32A
// Retun Value		: 4 read data
// Argment Value	: None
// Explanation		: Read From IO area Command
// History			: First edition 						
//********************************************************************************
void IORead4times32A( unsigned int* Dat )
{
#ifdef __EXTRA_E0_COMMAND__
	UINT8 UcBuf[16];
	CntRd( 0xE8, UcBuf, 16 )  ;
	
	Dat[0] = ((UINT32)UcBuf[0]<<24) | ((UINT32)UcBuf[1]<<16) | ((UINT32)UcBuf[2]<<8) | (UINT32)UcBuf[3] ;
	Dat[1] = ((UINT32)UcBuf[4]<<24) | ((UINT32)UcBuf[5]<<16) | ((UINT32)UcBuf[6]<<8) | (UINT32)UcBuf[7] ;
	Dat[2] = ((UINT32)UcBuf[8]<<24) | ((UINT32)UcBuf[9]<<16) | ((UINT32)UcBuf[10]<<8) | (UINT32)UcBuf[11] ;
	Dat[3] = ((UINT32)UcBuf[12]<<24) | ((UINT32)UcBuf[13]<<16) | ((UINT32)UcBuf[14]<<8) | (UINT32)UcBuf[15] ;	


#else	
	RamRead32A( CMD_IO_DAT_ACCESS , &Dat[0] ) ;
	RamRead32A( CMD_IO_DAT_ACCESS , &Dat[1] ) ;
	RamRead32A( CMD_IO_DAT_ACCESS , &Dat[2] ) ;
	RamRead32A( CMD_IO_DAT_ACCESS , &Dat[3] ) ;
#endif
}

/*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*/
/* function name    : CCITT_CRC16                                                        */
/* input parameter  :                                                                    */
/* output parameter :                                                                    */
/* comment          : CCITT CRC-16(FAX)                                                  */
/*                    CRC‰‰ŽZ‚ÍAŒë‚èŒŸo”\—Í‚Í‘å‚«‚¢‚ªAƒVƒŠƒAƒ‹ˆ—‚Ì‚½‚ß•‰‰×‚ªd‚¢    */
/*                                                                            2015.08.25 */
/*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*/
void CRC16_main( unsigned char *p, int Num )
{
	unsigned int tmp0, tmp5, tmp12;
	unsigned int temp, data;
	int i = 0, j = 0;

	for(i=0 ; i<Num ; i++) {
		temp = (unsigned int)*p++;		// ƒf[ƒ^‚ðÝ’è

		for(j=0 ; j<8 ; j++) {
			data = temp & 0x00000001;	// 1bit(LSB)‚ð’Šo
			temp = temp >> 1;

            tmp0 = ((CRC_Reg >> 15) ^ data) & 0x00000001;
            tmp5 = (((tmp0 << 4) ^ CRC_Reg) & 0x00000010) << 1;
            tmp12 = (((tmp0 << 11) ^ CRC_Reg) & 0x00000800) << 1;
            CRC_Reg = (CRC_Reg << 1) & 0x0000efde;
            CRC_Reg = CRC_Reg | tmp0 | tmp5 | tmp12;
		}
	}
}

//********************************************************************************
// Function Name 	: [Extra E0 Command] IOWriteDouble32A
// Retun Value		: None
// Argment Value	: IOadrs1, IOdata1, IOadrs2, IOdata2
// Explanation		: Write data to IO area Command
// History			: First edition 						
//********************************************************************************
void IOWriteDouble32A( unsigned int IOadrs1, unsigned int IOdata1, unsigned int IOadrs2, unsigned int IOdata2 )
{
#ifdef __EXTRA_E0_COMMAND__
	unsigned char UcBuf[15];
	UcBuf[0] = 0xE8;
	UcBuf[1] = (UINT8)(IOdata1 >> 24);
	UcBuf[2] = (UINT8)(IOdata1 >> 16);
	UcBuf[3] = (UINT8)(IOdata1 >> 8);
	UcBuf[4] = (UINT8)(IOdata1 >> 0);
	UcBuf[5] = (UINT8)(IOadrs1 >> 16);
	UcBuf[6] = (UINT8)(IOadrs1 >> 8);
	UcBuf[7] = (UINT8)(IOadrs1 >> 0);
	UcBuf[8] = (UINT8)(IOdata2 >> 24);
	UcBuf[9] = (UINT8)(IOdata2 >> 16);
	UcBuf[10] = (UINT8)(IOdata2 >> 8);
	UcBuf[11] = (UINT8)(IOdata2 >> 0);
	UcBuf[12] = (UINT8)(IOadrs2 >> 16);
	UcBuf[13] = (UINT8)(IOadrs2 >> 8);
	UcBuf[14] = (UINT8)(IOadrs2 >> 0);
	CntWrt( UcBuf, 15 ) ;
#else
	RamWrite32A( CMD_IO_ADR_ACCESS, IOadrs1 ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, IOdata1 ) ;					// TPGS Flash spec.  min. 2.5usec max. 3.15uec
	RamWrite32A( CMD_IO_ADR_ACCESS, IOadrs2 ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, IOdata2 ) ;					// TPGS Flash spec.  min. 2.5usec max. 3.15uec
#endif	
};

//********************************************************************************
// Function Name 	: FlashNVR_ReadData_ByteA
// Retun Value		: NON
// Argment Value	: NON
// Explanation		: <Flash Memory> Read Data
// History			: First edition 						
//********************************************************************************
void FlashNVR_ReadData_ByteA( unsigned short SetAddress, unsigned char * ReadPtr, unsigned short Num )
{
	FlashNVR_ReadData_Byte( MakeNVRSelIdx(SetAddress), (unsigned char)(SetAddress & 0xFF), ReadPtr, Num ) ;
}

unsigned short MakeNVRSelIdx( unsigned short UsAddress )
{
	// 0x0000 ~ 0x00FF -> 0
	// 0x0100 ~ 0x01FF -> 1
	// 0x0200 ~ 0x02FF -> 2
	return ((UsAddress >> 8) & 0x03);
}

//********************************************************************************
// Function Name 	: WPB level read
// Retun Value		: 0: WPB active error , 1: WPB active
// Argment Value	: NON
// Explanation		: Read WPB level
// History			: First edition 						
//********************************************************************************
unsigned char ReadWPB( void )

{
#ifdef __OIS_TYPE_XC__					// for LC898123XC	
	return ( 1 ) ;
#else		
/*HTC_START*/
#if 0
	UINT32	UlReadVal, UlCnt=0;
#else
    unsigned int UlReadVal, UlCnt=0;
#endif
/*HTC_END*/
	do{
		RamWrite32A( CMD_IO_ADR_ACCESS, IOPLEVR ) ;		
		RamRead32A ( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
        pr_info("%s:UlReadVal = %u UlCnt = %u \n", __func__, UlReadVal, UlCnt);
		if( (UlReadVal & 0x0400) != 0 )	return ( 1 ) ;
		WitTim( 1 );		
	}while ( UlCnt++ < 10 );
    pr_info("[OIS_Cali]%s:return 0  \n", __func__);

	return ( 0 );
#endif
}

void WitTim( unsigned short	UsWitTim )
{
    mdelay(UsWitTim);
}

void RamWrite32A( unsigned short RamAddr, unsigned int RamData )
{
//Add 32 bit I2C writing function
	int rc = 0;
	uint8_t data[4] = {0,0,0,0};
	struct msm_sensor_ctrl_t *s_ctrl = g_s_ctrl;

	data[0] = (RamData >> 24) & 0xFF;
	data[1] = (RamData >> 16) & 0xFF;
	data[2] = (RamData >> 8)  & 0xFF;
	data[3] = (RamData) & 0xFF;
	
	rc = s_ctrl->sensor_i2c_client->i2c_func_tbl->i2c_write_seq(
		s_ctrl->sensor_i2c_client, RamAddr, &data[0], 4);
	if (rc < 0)
		pr_err("[OIS] %s : write failed\n", __func__);
}

void RamRead32A( unsigned short RamAddr, unsigned int * ReadData )
//void RamRead32A( unsigned short RamAddr, void * ReadData )
{
//Add 32 bit I2C writing function   
	int rc = 0;
	uint8_t buf[4] = {0,0,0,0};
	struct msm_sensor_ctrl_t *s_ctrl = g_s_ctrl;

	rc = s_ctrl->sensor_i2c_client->i2c_func_tbl->i2c_read_seq(
		s_ctrl->sensor_i2c_client, RamAddr, &buf[0], 4);
	if (rc < 0)
		pr_err("[OIS] %s : read failed\n", __func__);
	else
		*ReadData = (buf[0] << 24) | (buf[1] << 16) | (buf[2] << 8) | buf[3];
}
 
unsigned short MakeNVRSel( unsigned short UsAddress )
{
        // 0x0000 ~ 0x00FF -> SEL 1
        // 0x0100 ~ 0x01FF -> SEL 2
        // 0x0200 ~ 0x02FF -> SEL 4
        return 1 << ((UsAddress >> 8) & 0x03);
}
 
unsigned int MakeNVRDat( unsigned short UsAddress, unsigned char UcData )
{
        // 0x0000 ~ 0x00FF -> 00 00 00 xx
        // 0x0100 ~ 0x01FF -> 00 00 xx 00
        // 0x0200 ~ 0x02FF -> 00 xx 00 00
        return (unsigned int)UcData << (((UsAddress >> 8) & 0x03) * 8);
}
 
unsigned char MakeDatNVR( unsigned short UsAddress, unsigned int UlData )
{
        return (unsigned char)((UlData >> (((UsAddress >> 8) & 0x03) * 8)) & 0xFF);
}
 
void WPBCtrl( unsigned char UcCtrl )
{
    int rc = 0;
#if 1
    pr_info("[OIS_Cali]%s:E 1\n", __func__);
        if (UcCtrl == 0)
        {       // Write Protect ON
            rc = gpio_request_one(g_GYRO_info->flash_rw, 0, "flash_rw");
            pr_info("[OIS_Cali]%s : Write Protect ON  flash_rw = %d\n", __func__, g_GYRO_info->flash_rw);
            if (rc < 0)
                pr_err("[OIS_Cali]%s:GPIO(%d) request failed", __func__,g_GYRO_info->flash_rw);

            if (g_GYRO_info->flash_rw != 0){
                gpio_set_value_cansleep(g_GYRO_info->flash_rw,0);
                mdelay(5);
                gpio_free(g_GYRO_info->flash_rw);
            }
            else
                pr_err("[OIS_Cali]%s:GPIO(%d) g_GYRO_info->flash_rw failed\n", __func__, g_GYRO_info->flash_rw);

            pr_info("[OIS_Cali]%s:Write Protect ON \n", __func__);
        } else {
                // Write Protect OFF
            rc = gpio_request_one(g_GYRO_info->flash_rw, 0, "flash_rw");
                pr_info("[OIS_Cali]%s:Write Protect OFF  flash_rw = %d\n", __func__,g_GYRO_info->flash_rw);
            if (rc < 0)
                pr_err("[OIS_Cali]%s:GPIO(%d) request failed", __func__,g_GYRO_info->flash_rw);

            if (g_GYRO_info->flash_rw != 0){
                gpio_set_value_cansleep(g_GYRO_info->flash_rw,1);
                mdelay(5);
                gpio_free(g_GYRO_info->flash_rw);
            }
            else
                pr_err("[OIS_Cali]%s:GPIO(%d) g_GYRO_info->flash_rw failed\n", __func__, g_GYRO_info->flash_rw);

            pr_info("[OIS_Cali]%s:Write Protect OFF \n", __func__);
        }
#else
    pr_info("[OIS_Cali]%s:E 2\n", __func__);
        if (UcCtrl == 0)
        {       // Write Protect ON
            rc = gpio_request_one(g_GYRO_info->flash_rw, 0, "flash_rw");
            pr_info("[OIS_Cali]%s : Write Protect ON  flash_rw = %d\n", __func__, g_GYRO_info->flash_rw);
            if (rc < 0)
                pr_err("[OIS_Cali]%s:GPIO(%d) request failed", __func__,g_GYRO_info->flash_rw);

            if (g_GYRO_info->flash_rw != 0){
                gpio_direction_output(g_GYRO_info->flash_rw, 0);
                mdelay(5);
                gpio_free(g_GYRO_info->flash_rw);
            }
            else
                pr_err("[OIS_Cali]%s:GPIO(%d) g_GYRO_info->flash_rw failed\n", __func__, g_GYRO_info->flash_rw);

            pr_info("[OIS_Cali]%s:Write Protect ON \n", __func__);
        } else {
                // Write Protect OFF
            rc = gpio_request_one(g_GYRO_info->flash_rw, 0, "flash_rw");
                pr_info("[OIS_Cali]%s:Write Protect OFF  flash_rw = %d\n", __func__,g_GYRO_info->flash_rw);
            if (rc < 0)
                pr_err("[OIS_Cali]%s:GPIO(%d) request failed", __func__,g_GYRO_info->flash_rw);

            if (g_GYRO_info->flash_rw != 0){
                gpio_direction_output(g_GYRO_info->flash_rw, 1);
                mdelay(5);
                gpio_free(g_GYRO_info->flash_rw);
            }
            else
                pr_err("[OIS_Cali]%s:GPIO(%d) g_GYRO_info->flash_rw failed\n", __func__, g_GYRO_info->flash_rw);

            pr_info("[OIS_Cali]%s:Write Protect OFF \n", __func__);
        }
#endif
}





//********************************************************************************
//
//		<< LC898123 Evaluation Soft >>
//	    Program Name	: FlsCmd.c
//		Design			: K.abe
//		History			: First edition						
//********************************************************************************


//********************************************************************************
// Function Name 	: Initial Setting
// Retun Value		: NON
// Argment Value	: NON
// Explanation		: <Flash Memory> Initial Setting for Program & Erase
// History			: First edition 						
//********************************************************************************

void FlashInitialSetting( char val )
{
	unsigned int UlReadVal = 0;
	int i;

	// If CVER is 123*XD, skip this function
	RamWrite32A( CMD_IO_ADR_ACCESS, CVER_123 ) ;
	RamRead32A(  CMD_IO_DAT_ACCESS, &UlReadVal ) ;
	if( UlReadVal > 0xB4 ) {
		return ;
	}

	// Release RESET
	RamWrite32A( CMD_IO_ADR_ACCESS, SOFTRESET );
	RamRead32A ( CMD_IO_DAT_ACCESS, &UlReadVal );
	UlReadVal |= 0x00000010;									// Reset release
	
	RamWrite32A( CMD_IO_DAT_ACCESS, UlReadVal );

	// val not = 0 extend initialize
	if( val ) {
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_TPGS ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 118 ) ;					// TPGS Flash spec.  min. 2.5usec max. 3.15uec

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_TPROG ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 70 ) ;					// TPROG Flash spec.  min. 6usec max. 7.5usec

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_TERASES ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 92 ) ;					// TERASES Flash spec.  Flash spec.  min. 4msec max. 5msec

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_TERASEC ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 115 ) ;					// TERASEC Flash spec.  min. 40msec max. 50msec

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 7 ) ;

		//set Configuration Initialize
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 0x00000000	  ) ;		// FLA_NVR=1, A[8]=1, A[7..0]=0x00
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT ) ;		// 1 byte access
		RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_WPB ) ;		// Disable write protect
		RamWrite32A( CMD_IO_DAT_ACCESS, 1 ) ;
		WPBCtrl(WPB_OFF) ;										// Disable write protect

		for( i = 0; i < 8; i++ )
		{
			RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_WDAT ) ;
			RamWrite32A( CMD_IO_DAT_ACCESS, 0xFFFFFFFF ) ; 

			RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
			RamWrite32A( CMD_IO_DAT_ACCESS, 3) ;  				// Setconfig
		}

		// set auto configuration
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 0x00010100	  ) ;		// FLA_NVR=1, A[8]=1, A[7..0]=0x00
		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 7 ) ;

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
		RamWrite32A( CMD_IO_DAT_ACCESS, 7 ) ;  					// Auto configuration

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;		// Flash selector
		RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;

		RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_WPB ) ;		// Enable write protect
		RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;
		WPBCtrl(WPB_ON) ;										// Enable write protect
	}
}


//********************************************************************************
// Function Name 	: Reset Flash
// Retun Value		: NON
// Argment Value	: NON
// Explanation		: <Flash Memory> Reset flash memory
// History			: First edition 						
//********************************************************************************

void FlashReset(void)
{
	unsigned int UlReadVal = 0;

	// If CVER is 123*XD, skip this function
	RamWrite32A( CMD_IO_ADR_ACCESS, CVER_123 ) ;
	RamRead32A(  CMD_IO_DAT_ACCESS, &UlReadVal ) ;
	if( UlReadVal > 0xB4 ) {
		return ;
	}

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;			// Flash selector
	RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;

	// Set RESET
	RamWrite32A( CMD_IO_ADR_ACCESS, SOFTRESET ) ;
	RamRead32A ( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
	UlReadVal &= ~0x00000010;									// Reset set

	RamWrite32A( CMD_IO_DAT_ACCESS, UlReadVal ) ;
}


//********************************************************************************
// Function Name 	: FlashNVRSectorErase_Byte
// Retun Value		: Address : 0 ~ 767 (Byte)  3 sesion
// Argment Value	: NON
// Explanation		: <Flash Memory> Sector Erase
// History			: First edition 						
//********************************************************************************
int FlashNVRSectorErase_Byte( unsigned short SetAddress )
{
	unsigned char UcCnt;
	unsigned int UlReadVal = 0;
	
	FlashInitialSetting(1);										// ***** FLASH RELEASE *****

	// NVR Set
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;			// Set NVR address
	RamWrite32A( CMD_IO_DAT_ACCESS, 0x00010000	  ) ;
	// Sel Set
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;			// Flash selector
	RamWrite32A( CMD_IO_DAT_ACCESS, MakeNVRSel( SetAddress ) ) ;

	WPBCtrl(WPB_OFF) ;											// Disable write protect
	// WP disable
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_WPB ) ;			// Disable write protect
	RamWrite32A( CMD_IO_DAT_ACCESS, 1 ) ;
	
	// Execute
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 4 ) ;						// Sector Erase Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_INT ) ;	
	for ( UcCnt = 0; UcCnt < 100; UcCnt++ )						// TimeOut 
	{
		RamRead32A(  CMD_IO_DAT_ACCESS, &UlReadVal ) ;
		if( !(UlReadVal ==  0x80) ){
			break;
		}
	}
	// WriteProtect Enable
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_WPB ) ;			// Enable write protect
	RamWrite32A( CMD_IO_DAT_ACCESS,0 ) ;
	WPBCtrl(WPB_ON) ;											// Enable write protect

	FlashReset();												// ***** FLASH RESET *****
	return ( 0 );
}


//********************************************************************************
// Function Name 	: FlashNVR_ReadData_Byte
// Retun Value		: NON
// Argment Value	: Sel : selector 0 origin)
//					: SetAddress : address(0x00 ~ 0xFF)
//					: ReadPtr : char pointer
//					: Num : length for read
// Explanation		: <Flash Memory> Read Data
// History			: First edition 						
//********************************************************************************
void FlashNVR_ReadData_Byte( unsigned char Sel, unsigned char SetAddress, unsigned char * ReadPtr, unsigned short Num )
{
	unsigned short UsNum;
	unsigned int UlReadVal;

	if( Sel >= 3 ) return;
	if( Num == 0 || Num > 256 ) return; 
	if( SetAddress + Num > 256 ) return; 

	// Release RESET
	FlashResetRelease();
	// Auto configuration start
	FlashAutoConfig();

	// Count Set
	IOWrite32A( FLASHROM_ACSCNT	,  Num -1 ) ;			// for 1 byte read count
	// Sel Set
	IOWrite32A( FLASHROM_SEL	, (1<<Sel) ) ;			// Flash selector

	// NVR Addres Set
	IOWrite32A( FLASHROM_ADR	, 0x00010000 +  SetAddress ) ;		// Set NVR address
	// Read Start
	IOWrite32A( FLASHROM_CMD	, 1 ) ;					// Read Start		

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for ( UsNum = 0; UsNum < Num; UsNum++ )
	{
		RamRead32A(  CMD_IO_DAT_ACCESS, &UlReadVal ) ;
		ReadPtr[ UsNum ] = (unsigned char)(UlReadVal>>(Sel*8) );
	}

	FlashReset();												// ***** FLASH RESET *****
}

#ifdef __CRC_VERIFY__
/*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*/
/* function name    : CCITT_CRC16                                                        */
/* input parameter  :                                                                    */
/* output parameter :                                                                    */
/* comment          : CCITT CRC-16(FAX)                                                  */
/*                    CRCZÍAëèo\ÍÍå«¢ªAVAÌ½ß×ªd¢    */
/*                                                                            2015.08.25 */
/*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*/
unsigned int CRC_Reg = 0x0000ffff;
void CRC16_main( unsigned char *p, int Num )
{
	unsigned int tmp0, tmp5, tmp12;
	unsigned int temp, data;

	for(int i=0 ; i<Num ; i++) {
		temp = (unsigned int)*p++;		// f[^ðÝè

		for(int j=0 ; j<8 ; j++) {
			data = temp & 0x00000001;	// 1bit(LSB)ðo
			temp = temp >> 1;

            tmp0 = ((CRC_Reg >> 15) ^ data) & 0x00000001;
            tmp5 = (((tmp0 << 4) ^ CRC_Reg) & 0x00000010) << 1;
            tmp12 = (((tmp0 << 11) ^ CRC_Reg) & 0x00000800) << 1;
            CRC_Reg = (CRC_Reg << 1) & 0x0000efde;
            CRC_Reg = CRC_Reg | tmp0 | tmp5 | tmp12;
		}
	}
}

//********************************************************************************
// Function Name 	: FlashMainCrc
// Retun Value		: NON
// Argment Value	: UINT16 * pCRC
// Explanation		: Calculate the Main array's CRC16
// History			: First edition 						
//********************************************************************************
void FlashMainCrc( unsigned char * pCRC )
{
/*HTC_START*/
#if 0
	UINT32 UlNum;
	UINT32 UlReadVal;
	UINT8 UcFlaData[3];
#else
	unsigned int UlNum;
	unsigned int UlReadVal;
	unsigned char UcFlaData[3];
#endif
    /*HTC_END*/

	CRC_Reg = 0x0000ffff;
// Main Area Read 
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 7 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT	 ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 4096 - 1 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 1) ;  					// Read Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for (UlNum= 0 ; UlNum< 4096 ; UlNum++)
	{
		// LSB first 
		RamRead32A( CMD_IO_DAT_ACCESS , &UlReadVal ) ;
		UcFlaData[0] = UlReadVal & 0xFF;
		UcFlaData[1] = (UlReadVal >> 8) & 0xFF;
		UcFlaData[2] = (UlReadVal >> 16) & 0xFF;
		CRC16_main( UcFlaData, 3 );
	}
	pCRC[0] = (UINT8)(CRC_Reg>>8);
	pCRC[1] = (UINT8)CRC_Reg;

}

//********************************************************************************
// Function Name 	: FlashNvrCrc
// Retun Value		: NON
// Argment Value	: UINT16 * pCRC
// Explanation		: Calculate the NVR's CRC16
// History			: First edition 						
//********************************************************************************
void FlashNvrCrc( unsigned char * pCRC )
{
/*HTC_START*/
#if 0
	UINT32 UlNum;
	UINT32 UlReadVal;	
	UINT8 UcNvrData[2];
#else
	unsigned int UlNum;
	unsigned int UlReadVal;   
	unsigned char UcNvrData[2];
#endif
/*HTC_END*/

	CRC_Reg = 0x0000ffff;
// NVR0,1 Read
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;			// Flash selector
	RamWrite32A( CMD_IO_DAT_ACCESS, 3 ) ;						// NVR1_1 + NVR1_2
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;			// Set address
	RamWrite32A( CMD_IO_DAT_ACCESS, 0x00010000 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 256 - 1 ) ;					// for 256 bytes read count
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 1 ) ;  						// Read Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for ( UlNum = 0; UlNum < 256; UlNum++ )
	{
		// LSB first 	
		RamRead32A( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
		UcNvrData[0] = UlReadVal & 0xFF;				// NVR1_1
		UcNvrData[1] = (UlReadVal >> 8) & 0xFF;			// NVR1_2
		CRC16_main( UcNvrData, 2 );
	}
	pCRC[0] = (UINT8)(CRC_Reg>>8);
	pCRC[1] = (UINT8)CRC_Reg;

}
#else
//********************************************************************************
// Function Name 	: FlashMainMD5
// Retun Value		: NON
// Argment Value	: UINT8 * md5[16]
// Explanation		: Calculation for MD5 of Flash data Function
// History			: First edition 						
//********************************************************************************
void FlashMainMd5( unsigned char * pMD5 )
{
	unsigned int UlNum;
	unsigned int UlReadVal;
	unsigned char UcFlaData[3];

    md5_context ctx;

	md5_starts( &ctx );

// Main Area Read 
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 7 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 0 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT	 ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 4096 - 1 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 1) ;  					// Read Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;		
	for (UlNum= 0 ; UlNum< 4096 ; UlNum++)
	{
		// MSB first 	
		RamRead32A( CMD_IO_DAT_ACCESS , &UlReadVal ) ;
		UcFlaData[0] = (UlReadVal >> 16) & 0xFF;
		UcFlaData[1] = (UlReadVal >> 8) & 0xFF;
		UcFlaData[2] = UlReadVal & 0xFF;
		md5_update( &ctx, (unsigned char *)UcFlaData, 3 );
	}
	md5_finish( &ctx, pMD5 );

}

//********************************************************************************
// Function Name 	: FlashNvrMD5
// Retun Value		: NON
// Argment Value	: UINT8 * md5[16]
// Explanation		: Calculation for MD5 of Flash data Function
// History			: First edition 						
//********************************************************************************
void FlashNvrMd5( unsigned char * pMD5 )
{
	unsigned char UcNvrData[2];
	unsigned int UlNum;
	unsigned int UlReadVal;
    md5_context ctx;

	md5_starts( &ctx );

// NVR0,1 Read
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_SEL ) ;			// Flash selector
	RamWrite32A( CMD_IO_DAT_ACCESS, 3 ) ;						// NVR1_1 + NVR1_2
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ADR ) ;			// Set address
	RamWrite32A( CMD_IO_DAT_ACCESS, 0x00010000 ) ;
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_ACSCNT ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 256 - 1 ) ;					// for 256 bytes read count
	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_CMD ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS, 1 ) ;  						// Read Start

	RamWrite32A( CMD_IO_ADR_ACCESS, FLASHROM_RDAT ) ;
	for ( UlNum = 0; UlNum < 256; UlNum++ )
	{
		// MSB first 		
		RamRead32A( CMD_IO_DAT_ACCESS, &UlReadVal ) ;
		UcNvrData[0] = (UlReadVal >> 8) & 0xFF;			// NVR1_2
		UcNvrData[1] = UlReadVal & 0xFF;				// NVR1_1
		md5_update( &ctx, (unsigned char *)UcNvrData, 2 );
	}
	md5_finish( &ctx, pMD5 );

}
#endif


//********************************************************************************
//
//		<< LC898123 Evaluation Soft >>
//	    Program Name	: OisCmd.c
//		Design			: Y.Shigoeka
//		History			: First edition						
//********************************************************************************


//********************************************************************************
// Function Name 	: OscStb
// Retun Value		: NON
// Argment Value	: Command Parameter
// Explanation		: Osc Standby Function
// History			: First edition 						
//********************************************************************************
void	OscStb( void )
{
	RamWrite32A( CMD_IO_ADR_ACCESS , STBOSCPLL ) ;
	RamWrite32A( CMD_IO_DAT_ACCESS , OSC_STB ) ;
}

