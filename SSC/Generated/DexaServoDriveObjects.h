/*
* This source file is part of the EtherCAT Slave Stack Code licensed by Beckhoff Automation GmbH & Co KG, 33415 Verl, Germany.
* The corresponding license agreement applies. This hint shall not be removed.
*/

/**
* \addtogroup DexaServoDrive DexaServoDrive
* @{
*/

/**
\file DexaServoDriveObjects
\author ET9300Utilities.ApplicationHandler (Version 1.6.3.0) | EthercatSSC@beckhoff.com

\brief DexaServoDrive specific objects<br>
\brief NOTE : This file will be overwritten if a new object dictionary is generated!<br>
*/

#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
#define PROTO
#else
#define PROTO extern
#endif
/******************************************************************************
*                    Object 0x1600 : 0x1600RxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1600 0x1600 | 0x1600RxPdoMapping
* @{
* \brief Object 0x1600 (0x1600RxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - map control word<br>
* SubIndex 2 - map taget position<br>
* SubIndex 3 - map target velocity<br>
* SubIndex 4 - map mode of operation<br>
* SubIndex 5 - add 24bit padding to get an 32Bit object/process data structure<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1600[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 - map control word */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 - map taget position */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 - map target velocity */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 - map mode of operation */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 - add 24bit padding to get an 32Bit object/process data structure */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1600[] = "0x1600RxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - map control word */
UINT32 SI2; /* Subindex2 - map taget position */
UINT32 SI3; /* Subindex3 - map target velocity */
UINT32 SI4; /* Subindex4 - map mode of operation */
UINT32 SI5; /* Subindex5 - add 24bit padding to get an 32Bit object/process data structure */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1600;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1600 _0x1600RxPdoMapping0x1600
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={5,0x60400010,0x607A0020,0x60FF0020,0x60600008,0x00000018,0,0,0,0,0,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1601 : 0x1601RxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1601 0x1601 | 0x1601RxPdoMapping
* @{
* \brief Object 0x1601 (0x1601RxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - map control word<br>
* SubIndex 2 - map target position<br>
* SubIndex 3 - add 16bit padding to get an 32Bit object/process data structure<br>
* SubIndex 4<br>
* SubIndex 5<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1601[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 - map control word */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 - map target position */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 - add 16bit padding to get an 32Bit object/process data structure */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1601[] = "0x1601RxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - map control word */
UINT32 SI2; /* Subindex2 - map target position */
UINT32 SI3; /* Subindex3 - add 16bit padding to get an 32Bit object/process data structure */
UINT32 SI4; /* Subindex4 -  */
UINT32 SI5; /* Subindex5 -  */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1601;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1601 _0x1601RxPdoMapping0x1601
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={3,0x60400010,0x607A0020,0x00000010,0,0,0,0,0,0,0,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1602 : 0x1602RxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1602 0x1602 | 0x1602RxPdoMapping
* @{
* \brief Object 0x1602 (0x1602RxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1<br>
* SubIndex 2<br>
* SubIndex 3<br>
* SubIndex 4<br>
* SubIndex 5<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1602[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1602[] = "0x1602RxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 -  */
UINT32 SI2; /* Subindex2 -  */
UINT32 SI3; /* Subindex3 -  */
UINT32 SI4; /* Subindex4 -  */
UINT32 SI5; /* Subindex5 -  */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1602;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1602 _0x1602RxPdoMapping0x1602
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1A00 : 0x1A00TxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1A00 0x1A00 | 0x1A00TxPdoMapping
* @{
* \brief Object 0x1A00 (0x1A00TxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - map status word<br>
* SubIndex 2 - map actual position<br>
* SubIndex 3 - map actual velocity<br>
* SubIndex 4 - map mode of operation display<br>
* SubIndex 5 - add 24bit padding to get an 32Bit object/process data structure<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1A00[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 - map status word */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 - map actual position */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 - map actual velocity */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 - map mode of operation display */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 - add 24bit padding to get an 32Bit object/process data structure */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1A00[] = "0x1A00TxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - map status word */
UINT32 SI2; /* Subindex2 - map actual position */
UINT32 SI3; /* Subindex3 - map actual velocity */
UINT32 SI4; /* Subindex4 - map mode of operation display */
UINT32 SI5; /* Subindex5 - add 24bit padding to get an 32Bit object/process data structure */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1A00;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1A00 _0x1A00TxPdoMapping0x1A00
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={5,0x60410010,0x60640020,0x606C0020,0x60610008,0x00000018,0,0,0,0,0,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1A01 : 0x1A01TxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1A01 0x1A01 | 0x1A01TxPdoMapping
* @{
* \brief Object 0x1A01 (0x1A01TxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - map status word<br>
* SubIndex 2 - map actual position<br>
* SubIndex 3 - add 16bit padding to get an 32Bit object/process data structure<br>
* SubIndex 4<br>
* SubIndex 5<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1A01[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 - map status word */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 - map actual position */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 - add 16bit padding to get an 32Bit object/process data structure */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1A01[] = "0x1A01TxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 - map status word */
UINT32 SI2; /* Subindex2 - map actual position */
UINT32 SI3; /* Subindex3 - add 16bit padding to get an 32Bit object/process data structure */
UINT32 SI4; /* Subindex4 -  */
UINT32 SI5; /* Subindex5 -  */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1A01;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1A01 _0x1A01TxPdoMapping0x1A01
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={3,0x60410010,0x60640020,0x00000010,0,0,0,0,0,0,0,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1A02 : 0x1A02TxPdoMapping
******************************************************************************/
/**
* \addtogroup 0x1A02 0x1A02 | 0x1A02TxPdoMapping
* @{
* \brief Object 0x1A02 (0x1A02TxPdoMapping) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1<br>
* SubIndex 2<br>
* SubIndex 3<br>
* SubIndex 4<br>
* SubIndex 5<br>
* SubIndex 6<br>
* SubIndex 7<br>
* SubIndex 8<br>
* SubIndex 9<br>
* SubIndex 10<br>
* SubIndex 11<br>
* SubIndex 12<br>
* SubIndex 13<br>
* SubIndex 14<br>
* SubIndex 15<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1A02[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex1 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex2 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex3 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex4 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex5 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex6 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex7 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex8 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex9 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex10 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex11 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex12 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex13 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }, /* Subindex14 */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | ACCESS_WRITE_PREOP }}; /* Subindex15 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x1A02[] = "0x1A02TxPdoMapping\000"
"SubIndex 001\000"
"SubIndex 002\000"
"SubIndex 003\000"
"SubIndex 004\000"
"SubIndex 005\000"
"SubIndex 006\000"
"SubIndex 007\000"
"SubIndex 008\000"
"SubIndex 009\000"
"SubIndex 010\000"
"SubIndex 011\000"
"SubIndex 012\000"
"SubIndex 013\000"
"SubIndex 014\000"
"SubIndex 015\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SI1; /* Subindex1 -  */
UINT32 SI2; /* Subindex2 -  */
UINT32 SI3; /* Subindex3 -  */
UINT32 SI4; /* Subindex4 -  */
UINT32 SI5; /* Subindex5 -  */
UINT32 SI6; /* Subindex6 -  */
UINT32 SI7; /* Subindex7 -  */
UINT32 SI8; /* Subindex8 -  */
UINT32 SI9; /* Subindex9 -  */
UINT32 SI10; /* Subindex10 -  */
UINT32 SI11; /* Subindex11 -  */
UINT32 SI12; /* Subindex12 -  */
UINT32 SI13; /* Subindex13 -  */
UINT32 SI14; /* Subindex14 -  */
UINT32 SI15; /* Subindex15 -  */
} OBJ_STRUCT_PACKED_END
TOBJ1A02;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1A02 _0x1A02TxPdoMapping0x1A02
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={10,0x52000120,0x52000220,0x52010120,0x52010220,0x52030120,0x52030220,0x52020120,0x52020220,0x52030420,0x52020420,0,0,0,0,0}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1C12 : SM2 assignment
******************************************************************************/
/**
* \addtogroup 0x1C12 0x1C12 | SM2 assignment
* @{
* \brief Object 0x1C12 (SM2 assignment) definition
*/
#ifdef _OBJD_
/**
* \brief Entry descriptions<br>
* 
* Subindex 0<br>
* Subindex 1 - n (the same entry description is used)<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C12[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | ACCESS_WRITE_PREOP }};

/**
* \brief Object name definition<br>
* For Subindex 1 to n the syntax 'Subindex XXX' is used
*/
OBJCONST UCHAR OBJMEM aName0x1C12[] = "SM2 assignment\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;  /**< \brief Subindex 0 */
UINT16 aEntries[2];  /**< \brief Subindex 1 - 2 */
} OBJ_STRUCT_PACKED_END
TOBJ1C12;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1C12 sRxPDOassign
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={1,{0x1600,0}}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x1C13 : SM3 assignment
******************************************************************************/
/**
* \addtogroup 0x1C13 0x1C13 | SM3 assignment
* @{
* \brief Object 0x1C13 (SM3 assignment) definition
*/
#ifdef _OBJD_
/**
* \brief Entry descriptions<br>
* 
* Subindex 0<br>
* Subindex 1 - n (the same entry description is used)<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x1C13[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ | ACCESS_WRITE_PREOP },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | ACCESS_WRITE_PREOP }};

/**
* \brief Object name definition<br>
* For Subindex 1 to n the syntax 'Subindex XXX' is used
*/
OBJCONST UCHAR OBJMEM aName0x1C13[] = "SM3 assignment\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;  /**< \brief Subindex 0 */
UINT16 aEntries[2];  /**< \brief Subindex 1 - 2 */
} OBJ_STRUCT_PACKED_END
TOBJ1C13;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ1C13 sTxPDOassign
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={1,{0x1A00,0}}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2000 : Firmware Information
******************************************************************************/
/**
* \addtogroup 0x2000 0x2000 | Firmware Information
* @{
* \brief Object 0x2000 (Firmware Information) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Firmware Info 1<br>
* SubIndex 2 - Firmware Info 2<br>
* SubIndex 3 - Firmware Info 3<br>
* SubIndex 4 - Firmware Info 4<br>
* SubIndex 5 - Firmware Info 5<br>
* SubIndex 6 - Firmware Info 6<br>
* SubIndex 7 - Firmware Info 7<br>
* SubIndex 8 - Firmware Info 8<br>
* SubIndex 9 - Firmware Info 9<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x2000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex1 - Firmware Info 1 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex2 - Firmware Info 2 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex3 - Firmware Info 3 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex4 - Firmware Info 4 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex5 - Firmware Info 5 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex6 - Firmware Info 6 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex7 - Firmware Info 7 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }, /* Subindex8 - Firmware Info 8 */
{ DEFTYPE_VISIBLESTRING , 0x30 , ACCESS_READ }}; /* Subindex9 - Firmware Info 9 */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x2000[] = "Firmware Information\000"
"Firmware Info 1\000"
"Firmware Info 2\000"
"Firmware Info 3\000"
"Firmware Info 4\000"
"Firmware Info 5\000"
"Firmware Info 6\000"
"Firmware Info 7\000"
"Firmware Info 8\000"
"Firmware Info 9\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
CHAR FirmwareInfo1[6]; /* Subindex1 - Firmware Info 1 */
CHAR FirmwareInfo2[6]; /* Subindex2 - Firmware Info 2 */
CHAR FirmwareInfo3[6]; /* Subindex3 - Firmware Info 3 */
CHAR FirmwareInfo4[6]; /* Subindex4 - Firmware Info 4 */
CHAR FirmwareInfo5[6]; /* Subindex5 - Firmware Info 5 */
CHAR FirmwareInfo6[6]; /* Subindex6 - Firmware Info 6 */
CHAR FirmwareInfo7[6]; /* Subindex7 - Firmware Info 7 */
CHAR FirmwareInfo8[6]; /* Subindex8 - Firmware Info 8 */
CHAR FirmwareInfo9[6]; /* Subindex9 - Firmware Info 9 */
} OBJ_STRUCT_PACKED_END
TOBJ2000;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ2000 FirmwareInformation0x2000
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={9,"v2.0.4","v1.0.0","v1.0.0","v1.0.0","v1.0.0","v1.0.0","v1.0.0","v1.0.0","v1.0.0"}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2001 : SelfCheck Status
******************************************************************************/
/**
* \addtogroup 0x2001 0x2001 | SelfCheck Status
* @{
* \brief Object 0x2001 (SelfCheck Status) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2001 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2001[] = "SelfCheck Status\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 SelfCheckStatus0x2001;
/** @}*/



/******************************************************************************
*                    Object 0x2008 : Encoder Raw Value
******************************************************************************/
/**
* \addtogroup 0x2008 0x2008 | Encoder Raw Value
* @{
* \brief Object 0x2008 (Encoder Raw Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2008 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2008[] = "Encoder Raw Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 EncoderRawValue0x2008;
/** @}*/



/******************************************************************************
*                    Object 0x2009 : MultiTurn Rounds
******************************************************************************/
/**
* \addtogroup 0x2009 0x2009 | MultiTurn Rounds
* @{
* \brief Object 0x2009 (MultiTurn Rounds) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2009 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2009[] = "MultiTurn Rounds\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 MultiTurnRounds0x2009;
/** @}*/



/******************************************************************************
*                    Object 0x200A : Motor Temperature
******************************************************************************/
/**
* \addtogroup 0x200A 0x200A | Motor Temperature
* @{
* \brief Object 0x200A (Motor Temperature) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x200A = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x200A[] = "Motor Temperature\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 MotorTemperature0x200A;
/** @}*/



/******************************************************************************
*                    Object 0x200B : Board Temperature
******************************************************************************/
/**
* \addtogroup 0x200B 0x200B | Board Temperature
* @{
* \brief Object 0x200B (Board Temperature) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x200B = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x200B[] = "Board Temperature\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 BoardTemperature0x200B;
/** @}*/



/******************************************************************************
*                    Object 0x200C : DC Bus Voltage
******************************************************************************/
/**
* \addtogroup 0x200C 0x200C | DC Bus Voltage
* @{
* \brief Object 0x200C (DC Bus Voltage) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x200C = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x200C[] = "DC Bus Voltage\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 DCBusVoltage0x200C;
/** @}*/



/******************************************************************************
*                    Object 0x200D : Motor Power
******************************************************************************/
/**
* \addtogroup 0x200D 0x200D | Motor Power
* @{
* \brief Object 0x200D (Motor Power) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x200D = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x200D[] = "Motor Power\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 MotorPower0x200D;
/** @}*/



/******************************************************************************
*                    Object 0x2010 : Zero Point Offset
******************************************************************************/
/**
* \addtogroup 0x2010 0x2010 | Zero Point Offset
* @{
* \brief Object 0x2010 (Zero Point Offset) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2010 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2010[] = "Zero Point Offset\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 ZeroPointOffset0x2010;
/** @}*/



/******************************************************************************
*                    Object 0x2011 : Position Control Mode
******************************************************************************/
/**
* \addtogroup 0x2011 0x2011 | Position Control Mode
* @{
* \brief Object 0x2011 (Position Control Mode) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2011 = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2011[] = "Position Control Mode\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 PositionControlMode0x2011;
/** @}*/



/******************************************************************************
*                    Object 0x2012 : Phase Sequence Dir
******************************************************************************/
/**
* \addtogroup 0x2012 0x2012 | Phase Sequence Dir
* @{
* \brief Object 0x2012 (Phase Sequence Dir) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2012 = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2012[] = "Phase Sequence Dir\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 PhaseSequenceDir0x2012;
/** @}*/



/******************************************************************************
*                    Object 0x2013 : Brake Control
******************************************************************************/
/**
* \addtogroup 0x2013 0x2013 | Brake Control
* @{
* \brief Object 0x2013 (Brake Control) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2013 = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2013[] = "Brake Control\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 BrakeControl0x2013;
/** @}*/



/******************************************************************************
*                    Object 0x2014 : Over Voltage Threshold
******************************************************************************/
/**
* \addtogroup 0x2014 0x2014 | Over Voltage Threshold
* @{
* \brief Object 0x2014 (Over Voltage Threshold) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2014 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2014[] = "Over Voltage Threshold\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 OverVoltageThreshold0x2014
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0080
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2015 : Under Voltage Threshold
******************************************************************************/
/**
* \addtogroup 0x2015 0x2015 | Under Voltage Threshold
* @{
* \brief Object 0x2015 (Under Voltage Threshold) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2015 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2015[] = "Under Voltage Threshold\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 UnderVoltageThreshold0x2015
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0030
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2016 : Fault Count
******************************************************************************/
/**
* \addtogroup 0x2016 0x2016 | Fault Count
* @{
* \brief Object 0x2016 (Fault Count) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2016 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2016[] = "Fault Count\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 FaultCount0x2016;
/** @}*/



/******************************************************************************
*                    Object 0x2017 : Fault Retry Limit
******************************************************************************/
/**
* \addtogroup 0x2017 0x2017 | Fault Retry Limit
* @{
* \brief Object 0x2017 (Fault Retry Limit) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2017 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2017[] = "Fault Retry Limit\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 FaultRetryLimit0x2017;
/** @}*/



/******************************************************************************
*                    Object 0x2018 : Elec Angle Calibrate
******************************************************************************/
/**
* \addtogroup 0x2018 0x2018 | Elec Angle Calibrate
* @{
* \brief Object 0x2018 (Elec Angle Calibrate) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2018 = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2018[] = "Elec Angle Calibrate\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 ElecAngleCalibrate0x2018;
/** @}*/



/******************************************************************************
*                    Object 0x2020 : Electrical Angle
******************************************************************************/
/**
* \addtogroup 0x2020 0x2020 | Electrical Angle
* @{
* \brief Object 0x2020 (Electrical Angle) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2020 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2020[] = "Electrical Angle\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 ElectricalAngle0x2020;
/** @}*/



/******************************************************************************
*                    Object 0x2021 : Iq Reference
******************************************************************************/
/**
* \addtogroup 0x2021 0x2021 | Iq Reference
* @{
* \brief Object 0x2021 (Iq Reference) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2021 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2021[] = "Iq Reference\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 IqReference0x2021;
/** @}*/



/******************************************************************************
*                    Object 0x2022 : Id Reference
******************************************************************************/
/**
* \addtogroup 0x2022 0x2022 | Id Reference
* @{
* \brief Object 0x2022 (Id Reference) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2022 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2022[] = "Id Reference\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 IdReference0x2022;
/** @}*/



/******************************************************************************
*                    Object 0x2023 : Speed Hz
******************************************************************************/
/**
* \addtogroup 0x2023 0x2023 | Speed Hz
* @{
* \brief Object 0x2023 (Speed Hz) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2023 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2023[] = "Speed Hz\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedHz0x2023;
/** @}*/



/******************************************************************************
*                    Object 0x2024 : Position Loop Out RPM
******************************************************************************/
/**
* \addtogroup 0x2024 0x2024 | Position Loop Out RPM
* @{
* \brief Object 0x2024 (Position Loop Out RPM) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2024 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2024[] = "Position Loop Out RPM\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionLoopOutRPM0x2024;
/** @}*/



/******************************************************************************
*                    Object 0x2025 : Speed Loop Output
******************************************************************************/
/**
* \addtogroup 0x2025 0x2025 | Speed Loop Output
* @{
* \brief Object 0x2025 (Speed Loop Output) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2025 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2025[] = "Speed Loop Output\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedLoopOutput0x2025;
/** @}*/



/******************************************************************************
*                    Object 0x2030 : Speed Loop Kp
******************************************************************************/
/**
* \addtogroup 0x2030 0x2030 | Speed Loop Kp
* @{
* \brief Object 0x2030 (Speed Loop Kp) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2030 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2030[] = "Speed Loop Kp\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedLoopKp0x2030
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000666
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2031 : Speed Loop Ki
******************************************************************************/
/**
* \addtogroup 0x2031 0x2031 | Speed Loop Ki
* @{
* \brief Object 0x2031 (Speed Loop Ki) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2031 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2031[] = "Speed Loop Ki\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedLoopKi0x2031
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000001
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x2032 : Speed Loop Kp Startup
******************************************************************************/
/**
* \addtogroup 0x2032 0x2032 | Speed Loop Kp Startup
* @{
* \brief Object 0x2032 (Speed Loop Kp Startup) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2032 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2032[] = "Speed Loop Kp Startup\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedLoopKpStartup0x2032;
/** @}*/



/******************************************************************************
*                    Object 0x2033 : Speed Loop Ki Startup
******************************************************************************/
/**
* \addtogroup 0x2033 0x2033 | Speed Loop Ki Startup
* @{
* \brief Object 0x2033 (Speed Loop Ki Startup) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2033 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2033[] = "Speed Loop Ki Startup\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SpeedLoopKiStartup0x2033;
/** @}*/



/******************************************************************************
*                    Object 0x2034 : Position Loop Kp
******************************************************************************/
/**
* \addtogroup 0x2034 0x2034 | Position Loop Kp
* @{
* \brief Object 0x2034 (Position Loop Kp) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2034 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2034[] = "Position Loop Kp\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionLoopKp0x2034;
/** @}*/



/******************************************************************************
*                    Object 0x2035 : Position Loop Ki
******************************************************************************/
/**
* \addtogroup 0x2035 0x2035 | Position Loop Ki
* @{
* \brief Object 0x2035 (Position Loop Ki) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2035 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2035[] = "Position Loop Ki\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionLoopKi0x2035;
/** @}*/



/******************************************************************************
*                    Object 0x2036 : Position Loop Kp2
******************************************************************************/
/**
* \addtogroup 0x2036 0x2036 | Position Loop Kp2
* @{
* \brief Object 0x2036 (Position Loop Kp2) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2036 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2036[] = "Position Loop Kp2\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionLoopKp20x2036;
/** @}*/



/******************************************************************************
*                    Object 0x2037 : Position Loop Ki2
******************************************************************************/
/**
* \addtogroup 0x2037 0x2037 | Position Loop Ki2
* @{
* \brief Object 0x2037 (Position Loop Ki2) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2037 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2037[] = "Position Loop Ki2\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionLoopKi20x2037;
/** @}*/



/******************************************************************************
*                    Object 0x2038 : Current Loop Q Kp
******************************************************************************/
/**
* \addtogroup 0x2038 0x2038 | Current Loop Q Kp
* @{
* \brief Object 0x2038 (Current Loop Q Kp) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2038 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2038[] = "Current Loop Q Kp\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 CurrentLoopQKp0x2038;
/** @}*/



/******************************************************************************
*                    Object 0x2039 : Current Loop Q Ki
******************************************************************************/
/**
* \addtogroup 0x2039 0x2039 | Current Loop Q Ki
* @{
* \brief Object 0x2039 (Current Loop Q Ki) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2039 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2039[] = "Current Loop Q Ki\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 CurrentLoopQKi0x2039;
/** @}*/



/******************************************************************************
*                    Object 0x2040 : Iq Loop Vq Output
******************************************************************************/
/**
* \addtogroup 0x2040 0x2040 | Iq Loop Vq Output
* @{
* \brief Object 0x2040 (Iq Loop Vq Output) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2040 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2040[] = "Iq Loop Vq Output\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 IqLoopVqOutput0x2040;
/** @}*/



/******************************************************************************
*                    Object 0x2050 : I2t Overload Accum
******************************************************************************/
/**
* \addtogroup 0x2050 0x2050 | I2t Overload Accum
* @{
* \brief Object 0x2050 (I2t Overload Accum) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x2050 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x2050[] = "I2t Overload Accum\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 I2tOverloadAccum0x2050;
/** @}*/



/******************************************************************************
*                    Object 0x5000 : Control Authority
******************************************************************************/
/**
* \addtogroup 0x5000 0x5000 | Control Authority
* @{
* \brief Object 0x5000 (Control Authority) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5000 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5000[] = "Control Authority\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 ControlAuthority0x5000
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0002
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5001 : CAN Node Address
******************************************************************************/
/**
* \addtogroup 0x5001 0x5001 | CAN Node Address
* @{
* \brief Object 0x5001 (CAN Node Address) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5001 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5001[] = "CAN Node Address\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 CANNodeAddress0x5001
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0001
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5002 : CAN Control Timeout
******************************************************************************/
/**
* \addtogroup 0x5002 0x5002 | CAN Control Timeout
* @{
* \brief Object 0x5002 (CAN Control Timeout) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5002 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5002[] = "CAN Control Timeout\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 CANControlTimeout0x5002
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5003 : CAN Receive Counter
******************************************************************************/
/**
* \addtogroup 0x5003 0x5003 | CAN Receive Counter
* @{
* \brief Object 0x5003 (CAN Receive Counter) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5003 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5003[] = "CAN Receive Counter\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 CANReceiveCounter0x5003;
/** @}*/



/******************************************************************************
*                    Object 0x5004 : CAN Feedback Request
******************************************************************************/
/**
* \addtogroup 0x5004 0x5004 | CAN Feedback Request
* @{
* \brief Object 0x5004 (CAN Feedback Request) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5004 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5004[] = "CAN Feedback Request\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 CANFeedbackRequest0x5004;
/** @}*/



/******************************************************************************
*                    Object 0x5005 : CAN Feedback Period
******************************************************************************/
/**
* \addtogroup 0x5005 0x5005 | CAN Feedback Period
* @{
* \brief Object 0x5005 (CAN Feedback Period) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5005 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5005[] = "CAN Feedback Period\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 CANFeedbackPeriod0x5005;
/** @}*/



/******************************************************************************
*                    Object 0x5009 : Parameter Store Status
******************************************************************************/
/**
* \addtogroup 0x5009 0x5009 | Parameter Store Status
* @{
* \brief Object 0x5009 (Parameter Store Status) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5009 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5009[] = "Parameter Store Status\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 ParameterStoreStatus0x5009;
/** @}*/



/******************************************************************************
*                    Object 0x500A : Parameter Store Command
******************************************************************************/
/**
* \addtogroup 0x500A 0x500A | Parameter Store Command
* @{
* \brief Object 0x500A (Parameter Store Command) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x500A = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x500A[] = "Parameter Store Command\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 ParameterStoreCommand0x500A;
/** @}*/



/******************************************************************************
*                    Object 0x500B : Restore Defaults Command
******************************************************************************/
/**
* \addtogroup 0x500B 0x500B | Restore Defaults Command
* @{
* \brief Object 0x500B (Restore Defaults Command) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x500B = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x500B[] = "Restore Defaults Command\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 RestoreDefaultsCommand0x500B;
/** @}*/



/******************************************************************************
*                    Object 0x5010 : Electrical Alignment State
******************************************************************************/
/**
* \addtogroup 0x5010 0x5010 | Electrical Alignment State
* @{
* \brief Object 0x5010 (Electrical Alignment State) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5010 = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5010[] = "Electrical Alignment State\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 ElectricalAlignmentState0x5010;
/** @}*/



/******************************************************************************
*                    Object 0x5011 : Electrical Angle Offset
******************************************************************************/
/**
* \addtogroup 0x5011 0x5011 | Electrical Angle Offset
* @{
* \brief Object 0x5011 (Electrical Angle Offset) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5011 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5011[] = "Electrical Angle Offset\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 ElectricalAngleOffset0x5011;
/** @}*/



/******************************************************************************
*                    Object 0x5100 : Trial Mode
******************************************************************************/
/**
* \addtogroup 0x5100 0x5100 | Trial Mode
* @{
* \brief Object 0x5100 (Trial Mode) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5100 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5100[] = "Trial Mode\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialMode0x5100
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E9
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5101 : Trial Control Command
******************************************************************************/
/**
* \addtogroup 0x5101 0x5101 | Trial Control Command
* @{
* \brief Object 0x5101 (Trial Control Command) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5101 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5101[] = "Trial Control Command\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialControlCommand0x5101
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E9
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5102 : Trial Jog Direction
******************************************************************************/
/**
* \addtogroup 0x5102 0x5102 | Trial Jog Direction
* @{
* \brief Object 0x5102 (Trial Jog Direction) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5102 = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5102[] = "Trial Jog Direction\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 TrialJogDirection0x5102
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5103 : Trial Heartbeat
******************************************************************************/
/**
* \addtogroup 0x5103 0x5103 | Trial Heartbeat
* @{
* \brief Object 0x5103 (Trial Heartbeat) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5103 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5103[] = "Trial Heartbeat\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialHeartbeat0x5103
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5105 : Trial Jog Target Speed
******************************************************************************/
/**
* \addtogroup 0x5105 0x5105 | Trial Jog Target Speed
* @{
* \brief Object 0x5105 (Trial Jog Target Speed) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5105 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5105[] = "Trial Jog Target Speed\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialJogTargetSpeed0x5105
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5106 : Trial Jog Acceleration Time
******************************************************************************/
/**
* \addtogroup 0x5106 0x5106 | Trial Jog Acceleration Time
* @{
* \brief Object 0x5106 (Trial Jog Acceleration Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5106 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5106[] = "Trial Jog Acceleration Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialJogAccelerationTime0x5106
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5107 : Trial Jog Deceleration Time
******************************************************************************/
/**
* \addtogroup 0x5107 0x5107 | Trial Jog Deceleration Time
* @{
* \brief Object 0x5107 (Trial Jog Deceleration Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5107 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5107[] = "Trial Jog Deceleration Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialJogDecelerationTime0x5107
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5108 : Trial Jog Max Speed
******************************************************************************/
/**
* \addtogroup 0x5108 0x5108 | Trial Jog Max Speed
* @{
* \brief Object 0x5108 (Trial Jog Max Speed) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5108 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5108[] = "Trial Jog Max Speed\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialJogMaxSpeed0x5108
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5109 : Trial Ptp Speed
******************************************************************************/
/**
* \addtogroup 0x5109 0x5109 | Trial Ptp Speed
* @{
* \brief Object 0x5109 (Trial Ptp Speed) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5109 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5109[] = "Trial Ptp Speed\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialPtpSpeed0x5109
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510A : Trial Ptp Acceleration Time
******************************************************************************/
/**
* \addtogroup 0x510A 0x510A | Trial Ptp Acceleration Time
* @{
* \brief Object 0x510A (Trial Ptp Acceleration Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510A = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510A[] = "Trial Ptp Acceleration Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialPtpAccelerationTime0x510A
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510B : Trial Ptp Deceleration Time
******************************************************************************/
/**
* \addtogroup 0x510B 0x510B | Trial Ptp Deceleration Time
* @{
* \brief Object 0x510B (Trial Ptp Deceleration Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510B = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510B[] = "Trial Ptp Deceleration Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialPtpDecelerationTime0x510B
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510C : Trial In Position Wait Time
******************************************************************************/
/**
* \addtogroup 0x510C 0x510C | Trial In Position Wait Time
* @{
* \brief Object 0x510C (Trial In Position Wait Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510C = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510C[] = "Trial In Position Wait Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialInPositionWaitTime0x510C
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510D : Trial Position Target1
******************************************************************************/
/**
* \addtogroup 0x510D 0x510D | Trial Position Target1
* @{
* \brief Object 0x510D (Trial Position Target1) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510D = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510D[] = "Trial Position Target1\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TrialPositionTarget10x510D
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x000003E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510E : Trial Position Target2
******************************************************************************/
/**
* \addtogroup 0x510E 0x510E | Trial Position Target2
* @{
* \brief Object 0x510E (Trial Position Target2) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510E = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510E[] = "Trial Position Target2\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TrialPositionTarget20x510E
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x000003E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x510F : Trial Cycle Count
******************************************************************************/
/**
* \addtogroup 0x510F 0x510F | Trial Cycle Count
* @{
* \brief Object 0x510F (Trial Cycle Count) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x510F = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x510F[] = "Trial Cycle Count\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialCycleCount0x510F
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5110 : Trial Ptp Task Type
******************************************************************************/
/**
* \addtogroup 0x5110 0x5110 | Trial Ptp Task Type
* @{
* \brief Object 0x5110 (Trial Ptp Task Type) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5110 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5110[] = "Trial Ptp Task Type\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialPtpTaskType0x5110
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5111 : Trial Position Window
******************************************************************************/
/**
* \addtogroup 0x5111 0x5111 | Trial Position Window
* @{
* \brief Object 0x5111 (Trial Position Window) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5111 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5111[] = "Trial Position Window\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 TrialPositionWindow0x5111
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x000003E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5112 : Trial In Position Stable Time
******************************************************************************/
/**
* \addtogroup 0x5112 0x5112 | Trial In Position Stable Time
* @{
* \brief Object 0x5112 (Trial In Position Stable Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5112 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5112[] = "Trial In Position Stable Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialInPositionStableTime0x5112
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5113 : Trial Velocity Window
******************************************************************************/
/**
* \addtogroup 0x5113 0x5113 | Trial Velocity Window
* @{
* \brief Object 0x5113 (Trial Velocity Window) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5113 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5113[] = "Trial Velocity Window\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialVelocityWindow0x5113
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5114 : Trial Status
******************************************************************************/
/**
* \addtogroup 0x5114 0x5114 | Trial Status
* @{
* \brief Object 0x5114 (Trial Status) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5114 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5114[] = "Trial Status\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialStatus0x5114
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5115 : Trial Actual Enable
******************************************************************************/
/**
* \addtogroup 0x5115 0x5115 | Trial Actual Enable
* @{
* \brief Object 0x5115 (Trial Actual Enable) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5115 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5115[] = "Trial Actual Enable\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialActualEnable0x5115
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5116 : Trial Current Target
******************************************************************************/
/**
* \addtogroup 0x5116 0x5116 | Trial Current Target
* @{
* \brief Object 0x5116 (Trial Current Target) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5116 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5116[] = "Trial Current Target\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialCurrentTarget0x5116
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5117 : Trial Remaining Cycles
******************************************************************************/
/**
* \addtogroup 0x5117 0x5117 | Trial Remaining Cycles
* @{
* \brief Object 0x5117 (Trial Remaining Cycles) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5117 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5117[] = "Trial Remaining Cycles\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialRemainingCycles0x5117
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5118 : Trial Error
******************************************************************************/
/**
* \addtogroup 0x5118 0x5118 | Trial Error
* @{
* \brief Object 0x5118 (Trial Error) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5118 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5118[] = "Trial Error\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialError0x5118
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5119 : Trial Encoder Calibration Mode
******************************************************************************/
/**
* \addtogroup 0x5119 0x5119 | Trial Encoder Calibration Mode
* @{
* \brief Object 0x5119 (Trial Encoder Calibration Mode) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x5119 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x5119[] = "Trial Encoder Calibration Mode\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialEncoderCalibrationMode0x5119
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511A : Trial Encoder Spi Enable
******************************************************************************/
/**
* \addtogroup 0x511A 0x511A | Trial Encoder Spi Enable
* @{
* \brief Object 0x511A (Trial Encoder Spi Enable) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511A = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511A[] = "Trial Encoder Spi Enable\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialEncoderSpiEnable0x511A
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511B : Trial Vf Ud
******************************************************************************/
/**
* \addtogroup 0x511B 0x511B | Trial Vf Ud
* @{
* \brief Object 0x511B (Trial Vf Ud) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511B = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511B[] = "Trial Vf Ud\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TrialVfUd0x511B
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x000003E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511C : Trial Vf Frequency
******************************************************************************/
/**
* \addtogroup 0x511C 0x511C | Trial Vf Frequency
* @{
* \brief Object 0x511C (Trial Vf Frequency) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511C = { DEFTYPE_REAL32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511C[] = "Trial Vf Frequency\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO REAL32 TrialVfFrequency0x511C
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 1.401298E-42
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511D : Trial Vf Uq
******************************************************************************/
/**
* \addtogroup 0x511D 0x511D | Trial Vf Uq
* @{
* \brief Object 0x511D (Trial Vf Uq) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511D = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511D[] = "Trial Vf Uq\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TrialVfUq0x511D
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x000003E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511E : Trial Vf Command
******************************************************************************/
/**
* \addtogroup 0x511E 0x511E | Trial Vf Command
* @{
* \brief Object 0x511E (Trial Vf Command) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511E = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511E[] = "Trial Vf Command\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 TrialVfCommand0x511E
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x511F : CAN Trial Vf Actual
******************************************************************************/
/**
* \addtogroup 0x511F 0x511F | CAN Trial Vf Actual
* @{
* \brief Object 0x511F (CAN Trial Vf Actual) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x511F = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x511F[] = "CAN Trial Vf Actual\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 CANTrialVfActual0x511F
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5200 : Position Loop Monitor
******************************************************************************/
/**
* \addtogroup 0x5200 0x5200 | Position Loop Monitor
* @{
* \brief Object 0x5200 (Position Loop Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Position Reference<br>
* SubIndex 2 - Position Actual<br>
* SubIndex 3 - Position Error<br>
* SubIndex 4 - Velocity Output<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5200[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Position Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Position Actual */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Position Error */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex4 - Velocity Output */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5200[] = "Position Loop Monitor\000"
"Position Reference\000"
"Position Actual\000"
"Position Error\000"
"Velocity Output\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 PositionReference; /* Subindex1 - Position Reference */
INT32 PositionActual; /* Subindex2 - Position Actual */
INT32 PositionError; /* Subindex3 - Position Error */
INT32 VelocityOutput; /* Subindex4 - Velocity Output */
} OBJ_STRUCT_PACKED_END
TOBJ5200;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5200 PositionLoopMonitor0x5200
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={4,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5201 : Speed Loop Monitor
******************************************************************************/
/**
* \addtogroup 0x5201 0x5201 | Speed Loop Monitor
* @{
* \brief Object 0x5201 (Speed Loop Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Speed Reference<br>
* SubIndex 2 - Speed Actual<br>
* SubIndex 3 - Speed Error<br>
* SubIndex 4 - Speed Pi Output<br>
* SubIndex 5 - Iq Reference<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5201[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Speed Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Speed Actual */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Speed Error */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex4 - Speed Pi Output */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex5 - Iq Reference */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5201[] = "Speed Loop Monitor\000"
"Speed Reference\000"
"Speed Actual\000"
"Speed Error\000"
"Speed Pi Output\000"
"Iq Reference\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 SpeedReference; /* Subindex1 - Speed Reference */
INT32 SpeedActual; /* Subindex2 - Speed Actual */
INT32 SpeedError; /* Subindex3 - Speed Error */
INT32 SpeedPiOutput; /* Subindex4 - Speed Pi Output */
INT32 IqReference; /* Subindex5 - Iq Reference */
} OBJ_STRUCT_PACKED_END
TOBJ5201;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5201 SpeedLoopMonitor0x5201
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={5,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5202 : Id Loop Monitor
******************************************************************************/
/**
* \addtogroup 0x5202 0x5202 | Id Loop Monitor
* @{
* \brief Object 0x5202 (Id Loop Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Id Reference<br>
* SubIndex 2 - Id Actual<br>
* SubIndex 3 - Id Error<br>
* SubIndex 4 - Vd Output<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5202[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Id Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Id Actual */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Id Error */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex4 - Vd Output */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5202[] = "Id Loop Monitor\000"
"Id Reference\000"
"Id Actual\000"
"Id Error\000"
"Vd Output\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 IdReference; /* Subindex1 - Id Reference */
INT32 IdActual; /* Subindex2 - Id Actual */
INT32 IdError; /* Subindex3 - Id Error */
INT32 VdOutput; /* Subindex4 - Vd Output */
} OBJ_STRUCT_PACKED_END
TOBJ5202;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5202 IdLoopMonitor0x5202
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={4,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5203 : Iq Loop Monitor
******************************************************************************/
/**
* \addtogroup 0x5203 0x5203 | Iq Loop Monitor
* @{
* \brief Object 0x5203 (Iq Loop Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Iq Reference<br>
* SubIndex 2 - Iq Actual<br>
* SubIndex 3 - Iq Error<br>
* SubIndex 4 - Vq Output<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5203[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Iq Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Iq Actual */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Iq Error */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex4 - Vq Output */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5203[] = "Iq Loop Monitor\000"
"Iq Reference\000"
"Iq Actual\000"
"Iq Error\000"
"Vq Output\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 IqReference; /* Subindex1 - Iq Reference */
INT32 IqActual; /* Subindex2 - Iq Actual */
INT32 IqError; /* Subindex3 - Iq Error */
INT32 VqOutput; /* Subindex4 - Vq Output */
} OBJ_STRUCT_PACKED_END
TOBJ5203;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5203 IqLoopMonitor0x5203
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={4,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5204 : Torque Control Monitor
******************************************************************************/
/**
* \addtogroup 0x5204 0x5204 | Torque Control Monitor
* @{
* \brief Object 0x5204 (Torque Control Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Torque Reference<br>
* SubIndex 2 - Torque Sensor Actual<br>
* SubIndex 3 - Torque Estimated<br>
* SubIndex 4 - Torque Correction Iq<br>
* SubIndex 5 - Torque Status<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5204[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Torque Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Torque Sensor Actual */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Torque Estimated */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex4 - Torque Correction Iq */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex5 - Torque Status */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5204[] = "Torque Control Monitor\000"
"Torque Reference\000"
"Torque Sensor Actual\000"
"Torque Estimated\000"
"Torque Correction Iq\000"
"Torque Status\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 TorqueReference; /* Subindex1 - Torque Reference */
INT32 TorqueSensorActual; /* Subindex2 - Torque Sensor Actual */
INT32 TorqueEstimated; /* Subindex3 - Torque Estimated */
INT32 TorqueCorrectionIq; /* Subindex4 - Torque Correction Iq */
UINT32 TorqueStatus; /* Subindex5 - Torque Status */
} OBJ_STRUCT_PACKED_END
TOBJ5204;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5204 TorqueControlMonitor0x5204
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={5,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5205 : Current Feedback Monitor
******************************************************************************/
/**
* \addtogroup 0x5205 0x5205 | Current Feedback Monitor
* @{
* \brief Object 0x5205 (Current Feedback Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Phase U Current<br>
* SubIndex 2 - Phase V Current<br>
* SubIndex 3 - Phase W Current<br>
* SubIndex 4 - Alpha Current<br>
* SubIndex 5 - Beta Current<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5205[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Phase U Current */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Phase V Current */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Phase W Current */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex4 - Alpha Current */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex5 - Beta Current */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5205[] = "Current Feedback Monitor\000"
"Phase U Current\000"
"Phase V Current\000"
"Phase W Current\000"
"Alpha Current\000"
"Beta Current\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 PhaseUCurrent; /* Subindex1 - Phase U Current */
INT32 PhaseVCurrent; /* Subindex2 - Phase V Current */
INT32 PhaseWCurrent; /* Subindex3 - Phase W Current */
INT32 AlphaCurrent; /* Subindex4 - Alpha Current */
INT32 BetaCurrent; /* Subindex5 - Beta Current */
} OBJ_STRUCT_PACKED_END
TOBJ5205;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5205 CurrentFeedbackMonitor0x5205
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={5,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5206 : Encoder Angle Monitor
******************************************************************************/
/**
* \addtogroup 0x5206 0x5206 | Encoder Angle Monitor
* @{
* \brief Object 0x5206 (Encoder Angle Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Electrical Angle<br>
* SubIndex 2 - Motor Encoder Single Turn<br>
* SubIndex 3 - Output Encoder Single Turn<br>
* SubIndex 4 - Multi Turn Rounds<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5206[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Electrical Angle */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Motor Encoder Single Turn */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Output Encoder Single Turn */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex4 - Multi Turn Rounds */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5206[] = "Encoder Angle Monitor\000"
"Electrical Angle\000"
"Motor Encoder Single Turn\000"
"Output Encoder Single Turn\000"
"Multi Turn Rounds\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 ElectricalAngle; /* Subindex1 - Electrical Angle */
UINT32 MotorEncoderSingleTurn; /* Subindex2 - Motor Encoder Single Turn */
UINT32 OutputEncoderSingleTurn; /* Subindex3 - Output Encoder Single Turn */
INT32 MultiTurnRounds; /* Subindex4 - Multi Turn Rounds */
} OBJ_STRUCT_PACKED_END
TOBJ5206;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5206 EncoderAngleMonitor0x5206
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={4,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x5207 : Voltage Modulation Monitor
******************************************************************************/
/**
* \addtogroup 0x5207 0x5207 | Voltage Modulation Monitor
* @{
* \brief Object 0x5207 (Voltage Modulation Monitor) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Alpha Voltage Reference<br>
* SubIndex 2 - Beta Voltage Reference<br>
* SubIndex 3 - Dc Bus Voltage<br>
* SubIndex 4 - Phase U On Count<br>
* SubIndex 5 - Phase V On Count<br>
* SubIndex 6 - Phase W On Count<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x5207[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex1 - Alpha Voltage Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex2 - Beta Voltage Reference */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex3 - Dc Bus Voltage */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex4 - Phase U On Count */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }, /* Subindex5 - Phase V On Count */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING }}; /* Subindex6 - Phase W On Count */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x5207[] = "Voltage Modulation Monitor\000"
"Alpha Voltage Reference\000"
"Beta Voltage Reference\000"
"Dc Bus Voltage\000"
"Phase U On Count\000"
"Phase V On Count\000"
"Phase W On Count\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 AlphaVoltageReference; /* Subindex1 - Alpha Voltage Reference */
INT32 BetaVoltageReference; /* Subindex2 - Beta Voltage Reference */
INT32 DcBusVoltage; /* Subindex3 - Dc Bus Voltage */
UINT32 PhaseUOnCount; /* Subindex4 - Phase U On Count */
UINT32 PhaseVOnCount; /* Subindex5 - Phase V On Count */
UINT32 PhaseWOnCount; /* Subindex6 - Phase W On Count */
} OBJ_STRUCT_PACKED_END
TOBJ5207;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ5207 VoltageModulationMonitor0x5207
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={6,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x603F : Error Code
******************************************************************************/
/**
* \addtogroup 0x603F 0x603F | Error Code
* @{
* \brief Object 0x603F (Error Code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x603F = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x603F[] = "Error Code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 ErrorCode0x603F
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6040 : Control word
******************************************************************************/
/**
* \addtogroup 0x6040 0x6040 | Control word
* @{
* \brief Object 0x6040 (Control word) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6040 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6040[] = "Control word\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 ControlWord0x6040
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6041 : Statusword
******************************************************************************/
/**
* \addtogroup 0x6041 0x6041 | Statusword
* @{
* \brief Object 0x6041 (Statusword) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6041 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6041[] = "Statusword\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 Statusword0x6041
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x605A : Quick stop option code
******************************************************************************/
/**
* \addtogroup 0x605A 0x605A | Quick stop option code
* @{
* \brief Object 0x605A (Quick stop option code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x605A = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x605A[] = "Quick stop option code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 QuickStopOptionCode0x605A
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x605B : Shutdown option code
******************************************************************************/
/**
* \addtogroup 0x605B 0x605B | Shutdown option code
* @{
* \brief Object 0x605B (Shutdown option code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x605B = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x605B[] = "Shutdown option code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 ShutdownOptionCode0x605B
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x605C : Disable operation option code
******************************************************************************/
/**
* \addtogroup 0x605C 0x605C | Disable operation option code
* @{
* \brief Object 0x605C (Disable operation option code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x605C = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x605C[] = "Disable operation option code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 DisableOperationOptionCode0x605C
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x605D : Halt Option Code
******************************************************************************/
/**
* \addtogroup 0x605D 0x605D | Halt Option Code
* @{
* \brief Object 0x605D (Halt Option Code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x605D = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x605D[] = "Halt Option Code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 HaltOptionCode0x605D
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0001
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x605E : Fault reaction option code
******************************************************************************/
/**
* \addtogroup 0x605E 0x605E | Fault reaction option code
* @{
* \brief Object 0x605E (Fault reaction option code) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x605E = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x605E[] = "Fault reaction option code\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 FaultReactionOptionCode0x605E
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6060 : Modes of operation
******************************************************************************/
/**
* \addtogroup 0x6060 0x6060 | Modes of operation
* @{
* \brief Object 0x6060 (Modes of operation) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6060 = { DEFTYPE_INTEGER8 , 0x08 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6060[] = "Modes of operation\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT8 ModesOfOperation0x6060
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6061 : Modes of operation display
******************************************************************************/
/**
* \addtogroup 0x6061 0x6061 | Modes of operation display
* @{
* \brief Object 0x6061 (Modes of operation display) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6061 = { DEFTYPE_INTEGER8 , 0x08 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6061[] = "Modes of operation display\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT8 ModesOfOperationDisplay0x6061
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6062 : Position Demand Value
******************************************************************************/
/**
* \addtogroup 0x6062 0x6062 | Position Demand Value
* @{
* \brief Object 0x6062 (Position Demand Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6062 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6062[] = "Position Demand Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionDemandValue0x6062
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6063 : Position Actual Internal Value
******************************************************************************/
/**
* \addtogroup 0x6063 0x6063 | Position Actual Internal Value
* @{
* \brief Object 0x6063 (Position Actual Internal Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6063 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6063[] = "Position Actual Internal Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionActualInternalValue0x6063
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6064 : Position actual value
******************************************************************************/
/**
* \addtogroup 0x6064 0x6064 | Position actual value
* @{
* \brief Object 0x6064 (Position actual value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6064 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6064[] = "Position actual value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionActualValue0x6064
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6065 : Following error window
******************************************************************************/
/**
* \addtogroup 0x6065 0x6065 | Following error window
* @{
* \brief Object 0x6065 (Following error window) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6065 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6065[] = "Following error window\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 FollowingErrorWindow0x6065
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6066 : Following Error Time Out
******************************************************************************/
/**
* \addtogroup 0x6066 0x6066 | Following Error Time Out
* @{
* \brief Object 0x6066 (Following Error Time Out) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6066 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6066[] = "Following Error Time Out\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 FollowingErrorTimeOut0x6066
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6067 : SubIndex 000
******************************************************************************/
/**
* \addtogroup 0x6067 0x6067 | SubIndex 000
* @{
* \brief Object 0x6067 (SubIndex 000) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6067 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6067[] = "SubIndex 000\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 SubIndex0000x6067;
/** @}*/



/******************************************************************************
*                    Object 0x6068 : Position Window Time
******************************************************************************/
/**
* \addtogroup 0x6068 0x6068 | Position Window Time
* @{
* \brief Object 0x6068 (Position Window Time) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6068 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6068[] = "Position Window Time\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 PositionWindowTime0x6068
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0A00
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x606C : Velocity Actual Value
******************************************************************************/
/**
* \addtogroup 0x606C 0x606C | Velocity Actual Value
* @{
* \brief Object 0x606C (Velocity Actual Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x606C = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x606C[] = "Velocity Actual Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 VelocityActualValue0x606C
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6071 : Target Torque Value
******************************************************************************/
/**
* \addtogroup 0x6071 0x6071 | Target Torque Value
* @{
* \brief Object 0x6071 (Target Torque Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6071 = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6071[] = "Target Torque Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 TargetTorqueValue0x6071;
/** @}*/



/******************************************************************************
*                    Object 0x6072 : Max Torque
******************************************************************************/
/**
* \addtogroup 0x6072 0x6072 | Max Torque
* @{
* \brief Object 0x6072 (Max Torque) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6072 = { DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6072[] = "Max Torque\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT16 MaxTorque0x6072
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x03E8
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6077 : Torque actual value
******************************************************************************/
/**
* \addtogroup 0x6077 0x6077 | Torque actual value
* @{
* \brief Object 0x6077 (Torque actual value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6077 = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6077[] = "Torque actual value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TorqueActualValue0x6077
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6078 : Current Actual Value
******************************************************************************/
/**
* \addtogroup 0x6078 0x6078 | Current Actual Value
* @{
* \brief Object 0x6078 (Current Actual Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6078 = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6078[] = "Current Actual Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 CurrentActualValue0x6078
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x607A : Target position
******************************************************************************/
/**
* \addtogroup 0x607A 0x607A | Target position
* @{
* \brief Object 0x607A (Target position) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x607A = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x607A[] = "Target position\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TargetPosition0x607A
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x607C : Home Offset
******************************************************************************/
/**
* \addtogroup 0x607C 0x607C | Home Offset
* @{
* \brief Object 0x607C (Home Offset) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x607C = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x607C[] = "Home Offset\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 HomeOffset0x607C
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x607D : Software position limit
******************************************************************************/
/**
* \addtogroup 0x607D 0x607D | Software position limit
* @{
* \brief Object 0x607D (Software position limit) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Min position limit<br>
* SubIndex 2 - Max position limit<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x607D[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP }, /* Subindex1 - Min position limit */
{ DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP }}; /* Subindex2 - Max position limit */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x607D[] = "Software position limit\000"
"Min position limit\000"
"Max position limit\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
INT32 MinPositionLimit; /* Subindex1 - Min position limit */
INT32 MaxPositionLimit; /* Subindex2 - Max position limit */
} OBJ_STRUCT_PACKED_END
TOBJ607D;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ607D SoftwarePositionLimit0x607D
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={2,0x88CA6C00,0x77359400}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x607E : Polarity
******************************************************************************/
/**
* \addtogroup 0x607E 0x607E | Polarity
* @{
* \brief Object 0x607E (Polarity) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x607E = { DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x607E[] = "Polarity\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT8 Polarity0x607E
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x607F : Max Profile Velocity
******************************************************************************/
/**
* \addtogroup 0x607F 0x607F | Max Profile Velocity
* @{
* \brief Object 0x607F (Max Profile Velocity) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x607F = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x607F[] = "Max Profile Velocity\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 MaxProfileVelocity0x607F
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00784649
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6080 : Max Motor Speed
******************************************************************************/
/**
* \addtogroup 0x6080 0x6080 | Max Motor Speed
* @{
* \brief Object 0x6080 (Max Motor Speed) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6080 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6080[] = "Max Motor Speed\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 MaxMotorSpeed0x6080
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00003300
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6081 : Profile Velocity
******************************************************************************/
/**
* \addtogroup 0x6081 0x6081 | Profile Velocity
* @{
* \brief Object 0x6081 (Profile Velocity) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6081 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6081[] = "Profile Velocity\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 ProfileVelocity0x6081
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00053499
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6083 : Profile Acceleration
******************************************************************************/
/**
* \addtogroup 0x6083 0x6083 | Profile Acceleration
* @{
* \brief Object 0x6083 (Profile Acceleration) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6083 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6083[] = "Profile Acceleration\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 ProfileAcceleration0x6083
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x10699755
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6084 : Profile Deceleration
******************************************************************************/
/**
* \addtogroup 0x6084 0x6084 | Profile Deceleration
* @{
* \brief Object 0x6084 (Profile Deceleration) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6084 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6084[] = "Profile Deceleration\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 ProfileDeceleration0x6084
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x10699755
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6085 : Quick stop deceleration
******************************************************************************/
/**
* \addtogroup 0x6085 0x6085 | Quick stop deceleration
* @{
* \brief Object 0x6085 (Quick stop deceleration) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6085 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6085[] = "Quick stop deceleration\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 QuickStopDeceleration0x6085
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6098 : Homing Method
******************************************************************************/
/**
* \addtogroup 0x6098 0x6098 | Homing Method
* @{
* \brief Object 0x6098 (Homing Method) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6098 = { DEFTYPE_INTEGER8 , 0x08 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6098[] = "Homing Method\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT8 HomingMethod0x6098
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6099 : Homing Speeds
******************************************************************************/
/**
* \addtogroup 0x6099 0x6099 | Homing Speeds
* @{
* \brief Object 0x6099 (Homing Speeds) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Speed During Search For Switch<br>
* SubIndex 2 - Speed During Search For Zero<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x6099[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP }, /* Subindex1 - Speed During Search For Switch */
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP }}; /* Subindex2 - Speed During Search For Zero */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x6099[] = "Homing Speeds\000"
"Speed During Search For Switch\000"
"Speed During Search For Zero\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT32 SpeedDuringSearchForSwitch; /* Subindex1 - Speed During Search For Switch */
UINT32 SpeedDuringSearchForZero; /* Subindex2 - Speed During Search For Zero */
} OBJ_STRUCT_PACKED_END
TOBJ6099;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ6099 HomingSpeeds0x6099
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={2,0x00000000,0x00000000}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x609A : Homing Acceleration
******************************************************************************/
/**
* \addtogroup 0x609A 0x609A | Homing Acceleration
* @{
* \brief Object 0x609A (Homing Acceleration) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x609A = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READWRITE | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x609A[] = "Homing Acceleration\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 HomingAcceleration0x609A
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x60B2 : Torque Offset
******************************************************************************/
/**
* \addtogroup 0x60B2 0x60B2 | Torque Offset
* @{
* \brief Object 0x60B2 (Torque Offset) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x60B2 = { DEFTYPE_INTEGER16 , 0x10 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING | OBJACCESS_BACKUP };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x60B2[] = "Torque Offset\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT16 TorqueOffset0x60B2
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x0000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x60C2 : Interpolation time period
******************************************************************************/
/**
* \addtogroup 0x60C2 0x60C2 | Interpolation time period
* @{
* \brief Object 0x60C2 (Interpolation time period) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Interpolation time period value<br>
* SubIndex 2 - Interpolation time index<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0x60C2[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED8 , 0x08 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING }, /* Subindex1 - Interpolation time period value */
{ DEFTYPE_INTEGER8 , 0x08 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING }}; /* Subindex2 - Interpolation time index */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0x60C2[] = "Interpolation time period\000"
"Interpolation time period value\000"
"Interpolation time index\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT8 InterpolationTimePeriodValue; /* Subindex1 - Interpolation time period value */
INT8 InterpolationTimeIndex; /* Subindex2 - Interpolation time index */
} OBJ_STRUCT_PACKED_END
TOBJ60C2;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJ60C2 InterpolationTimePeriod0x60C2
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={2,0x00,0x00}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x60FC : Position Demand Internal Value
******************************************************************************/
/**
* \addtogroup 0x60FC 0x60FC | Position Demand Internal Value
* @{
* \brief Object 0x60FC (Position Demand Internal Value) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x60FC = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x60FC[] = "Position Demand Internal Value\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 PositionDemandInternalValue0x60FC
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x60FF : Target velocity
******************************************************************************/
/**
* \addtogroup 0x60FF 0x60FF | Target velocity
* @{
* \brief Object 0x60FF (Target velocity) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x60FF = { DEFTYPE_INTEGER32 , 0x20 , ACCESS_READWRITE | OBJACCESS_RXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x60FF[] = "Target velocity\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO INT32 TargetVelocity0x60FF
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000000
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0x6502 : Supported drive modes
******************************************************************************/
/**
* \addtogroup 0x6502 0x6502 | Supported drive modes
* @{
* \brief Object 0x6502 (Supported drive modes) definition
*/
#ifdef _OBJD_
/**
* \brief Entry description
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM sEntryDesc0x6502 = { DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ | OBJACCESS_TXPDOMAPPING };
/**
* \brief Object name
*/
OBJCONST UCHAR OBJMEM aName0x6502[] = "Supported drive modes\000\377";
#endif //#ifdef _OBJD_

/**
* \brief Object variable
*/
PROTO UINT32 SupportedDriveModes0x6502
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
= 0x00000180
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0xF000 : Modular Device Profile
******************************************************************************/
/**
* \addtogroup 0xF000 0xF000 | Modular Device Profile
* @{
* \brief Object 0xF000 (Modular Device Profile) definition
*/
#ifdef _OBJD_
/**
* \brief Object entry descriptions<br>
* <br>
* SubIndex 0<br>
* SubIndex 1 - Index distance <br>
* SubIndex 2 - Maximum number of modules <br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0xF000[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }, /* Subindex1 - Index distance  */
{ DEFTYPE_UNSIGNED16 , 0x10 , ACCESS_READ }}; /* Subindex2 - Maximum number of modules  */

/**
* \brief Object/Entry names
*/
OBJCONST UCHAR OBJMEM aName0xF000[] = "Modular Device Profile\000"
"Index distance \000"
"Maximum number of modules \000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16 u16SubIndex0;
UINT16 IndexDistance; /* Subindex1 - Index distance  */
UINT16 MaximumNumberOfModules; /* Subindex2 - Maximum number of modules  */
} OBJ_STRUCT_PACKED_END
TOBJF000;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJF000 ModularDeviceProfile0xF000
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={2,0x0800,0x0001}
#endif
;
/** @}*/



/******************************************************************************
*                    Object 0xF010 : Module Profile List
******************************************************************************/
/**
* \addtogroup 0xF010 0xF010 | Module Profile List
* @{
* \brief Object 0xF010 (Module Profile List) definition
*/
#ifdef _OBJD_
/**
* \brief Entry descriptions<br>
* 
* Subindex 0<br>
* Subindex 1 - n (the same entry description is used)<br>
*/
OBJCONST TSDOINFOENTRYDESC    OBJMEM asEntryDesc0xF010[] = {
{ DEFTYPE_UNSIGNED8 , 0x8 , ACCESS_READ },
{ DEFTYPE_UNSIGNED32 , 0x20 , ACCESS_READ }};

/**
* \brief Object name definition<br>
* For Subindex 1 to n the syntax 'Subindex XXX' is used
*/
OBJCONST UCHAR OBJMEM aName0xF010[] = "Module Profile List\000\377";
#endif //#ifdef _OBJD_

#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_
/**
* \brief Object structure
*/
typedef struct OBJ_STRUCT_PACKED_START {
UINT16   u16SubIndex0;  /**< \brief Subindex 0 */
UINT32 aEntries[1];  /**< \brief Subindex 1 - 1 */
} OBJ_STRUCT_PACKED_END
TOBJF010;
#endif //#ifndef _DEXA_SERVO_DRIVE_OBJECTS_H_

/**
* \brief Object variable
*/
PROTO TOBJF010 ModuleProfileList0xF010
#if defined(_DEXA_SERVO_DRIVE_) && (_DEXA_SERVO_DRIVE_ == 1)
={1,{0x00000000}}
#endif
;
/** @}*/





PROTO UINT8 ModeRead(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM * pData, UINT8 bCompleteAccess);
PROTO UINT8 PrmSscWrite(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM * pData, UINT8 bCompleteAccess);
PROTO UINT8 ModeWrite(UINT16 index, UINT8 subindex, UINT32 dataSize, UINT16 MBXMEM * pData, UINT8 bCompleteAccess);


#ifdef _OBJD_
TOBJECT    OBJMEM ApplicationObjDic[] = {
/* Object 0x1600 */
{NULL , NULL ,  0x1600 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1600 , aName0x1600 , &_0x1600RxPdoMapping0x1600 , NULL , NULL , 0x0000 },
/* Object 0x1601 */
{NULL , NULL ,  0x1601 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1601 , aName0x1601 , &_0x1601RxPdoMapping0x1601 , NULL , NULL , 0x0000 },
/* Object 0x1602 */
{NULL , NULL ,  0x1602 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1602 , aName0x1602 , &_0x1602RxPdoMapping0x1602 , NULL , NULL , 0x0000 },
/* Object 0x1A00 */
{NULL , NULL ,  0x1A00 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1A00 , aName0x1A00 , &_0x1A00TxPdoMapping0x1A00 , NULL , NULL , 0x0000 },
/* Object 0x1A01 */
{NULL , NULL ,  0x1A01 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1A01 , aName0x1A01 , &_0x1A01TxPdoMapping0x1A01 , NULL , NULL , 0x0000 },
/* Object 0x1A02 */
{NULL , NULL ,  0x1A02 , {DEFTYPE_PDOMAPPING , 15 | (OBJCODE_REC << 8)} , asEntryDesc0x1A02 , aName0x1A02 , &_0x1A02TxPdoMapping0x1A02 , NULL , NULL , 0x0000 },
/* Object 0x1C12 */
{NULL , NULL ,  0x1C12 , {DEFTYPE_UNSIGNED16 , 2 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C12 , aName0x1C12 , &sRxPDOassign , NULL , NULL , 0x0000 },
/* Object 0x1C13 */
{NULL , NULL ,  0x1C13 , {DEFTYPE_UNSIGNED16 , 2 | (OBJCODE_ARR << 8)} , asEntryDesc0x1C13 , aName0x1C13 , &sTxPDOassign , NULL , NULL , 0x0000 },
/* Object 0x2000 */
{NULL , NULL ,  0x2000 , {DEFTYPE_RECORD , 9 | (OBJCODE_REC << 8)} , asEntryDesc0x2000 , aName0x2000 , &FirmwareInformation0x2000 , NULL , NULL , 0x0000 },
/* Object 0x2001 */
{NULL , NULL ,  0x2001 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2001 , aName0x2001 , &SelfCheckStatus0x2001 , NULL , NULL , 0x0000 },
/* Object 0x2008 */
{NULL , NULL ,  0x2008 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2008 , aName0x2008 , &EncoderRawValue0x2008 , NULL , NULL , 0x0000 },
/* Object 0x2009 */
{NULL , NULL ,  0x2009 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2009 , aName0x2009 , &MultiTurnRounds0x2009 , NULL , NULL , 0x0000 },
/* Object 0x200A */
{NULL , NULL ,  0x200A , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x200A , aName0x200A , &MotorTemperature0x200A , NULL , NULL , 0x0000 },
/* Object 0x200B */
{NULL , NULL ,  0x200B , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x200B , aName0x200B , &BoardTemperature0x200B , NULL , NULL , 0x0000 },
/* Object 0x200C */
{NULL , NULL ,  0x200C , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x200C , aName0x200C , &DCBusVoltage0x200C , NULL , NULL , 0x0000 },
/* Object 0x200D */
{NULL , NULL ,  0x200D , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x200D , aName0x200D , &MotorPower0x200D , NULL , NULL , 0x0000 },
/* Object 0x2010 */
{NULL , NULL ,  0x2010 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2010 , aName0x2010 , &ZeroPointOffset0x2010 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x2011 */
{NULL , NULL ,  0x2011 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2011 , aName0x2011 , &PositionControlMode0x2011 , NULL , NULL , 0x0000 },
/* Object 0x2012 */
{NULL , NULL ,  0x2012 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2012 , aName0x2012 , &PhaseSequenceDir0x2012 , NULL , NULL , 0x0000 },
/* Object 0x2013 */
{NULL , NULL ,  0x2013 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2013 , aName0x2013 , &BrakeControl0x2013 , NULL , NULL , 0x0000 },
/* Object 0x2014 */
{NULL , NULL ,  0x2014 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2014 , aName0x2014 , &OverVoltageThreshold0x2014 , NULL , NULL , 0x0000 },
/* Object 0x2015 */
{NULL , NULL ,  0x2015 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2015 , aName0x2015 , &UnderVoltageThreshold0x2015 , NULL , NULL , 0x0000 },
/* Object 0x2016 */
{NULL , NULL ,  0x2016 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2016 , aName0x2016 , &FaultCount0x2016 , NULL , NULL , 0x0000 },
/* Object 0x2017 */
{NULL , NULL ,  0x2017 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2017 , aName0x2017 , &FaultRetryLimit0x2017 , NULL , NULL , 0x0000 },
/* Object 0x2018 */
{NULL , NULL ,  0x2018 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2018 , aName0x2018 , &ElecAngleCalibrate0x2018 , NULL , NULL , 0x0000 },
/* Object 0x2020 */
{NULL , NULL ,  0x2020 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2020 , aName0x2020 , &ElectricalAngle0x2020 , NULL , NULL , 0x0000 },
/* Object 0x2021 */
{NULL , NULL ,  0x2021 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2021 , aName0x2021 , &IqReference0x2021 , NULL , NULL , 0x0000 },
/* Object 0x2022 */
{NULL , NULL ,  0x2022 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2022 , aName0x2022 , &IdReference0x2022 , NULL , NULL , 0x0000 },
/* Object 0x2023 */
{NULL , NULL ,  0x2023 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2023 , aName0x2023 , &SpeedHz0x2023 , NULL , NULL , 0x0000 },
/* Object 0x2024 */
{NULL , NULL ,  0x2024 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2024 , aName0x2024 , &PositionLoopOutRPM0x2024 , NULL , NULL , 0x0000 },
/* Object 0x2025 */
{NULL , NULL ,  0x2025 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2025 , aName0x2025 , &SpeedLoopOutput0x2025 , NULL , NULL , 0x0000 },
/* Object 0x2030 */
{NULL , NULL ,  0x2030 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2030 , aName0x2030 , &SpeedLoopKp0x2030 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x2031 */
{NULL , NULL ,  0x2031 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2031 , aName0x2031 , &SpeedLoopKi0x2031 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x2032 */
{NULL , NULL ,  0x2032 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2032 , aName0x2032 , &SpeedLoopKpStartup0x2032 , NULL , NULL , 0x0000 },
/* Object 0x2033 */
{NULL , NULL ,  0x2033 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2033 , aName0x2033 , &SpeedLoopKiStartup0x2033 , NULL , NULL , 0x0000 },
/* Object 0x2034 */
{NULL , NULL ,  0x2034 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2034 , aName0x2034 , &PositionLoopKp0x2034 , NULL , NULL , 0x0000 },
/* Object 0x2035 */
{NULL , NULL ,  0x2035 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2035 , aName0x2035 , &PositionLoopKi0x2035 , NULL , NULL , 0x0000 },
/* Object 0x2036 */
{NULL , NULL ,  0x2036 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2036 , aName0x2036 , &PositionLoopKp20x2036 , NULL , NULL , 0x0000 },
/* Object 0x2037 */
{NULL , NULL ,  0x2037 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2037 , aName0x2037 , &PositionLoopKi20x2037 , NULL , NULL , 0x0000 },
/* Object 0x2038 */
{NULL , NULL ,  0x2038 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2038 , aName0x2038 , &CurrentLoopQKp0x2038 , NULL , NULL , 0x0000 },
/* Object 0x2039 */
{NULL , NULL ,  0x2039 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2039 , aName0x2039 , &CurrentLoopQKi0x2039 , NULL , NULL , 0x0000 },
/* Object 0x2040 */
{NULL , NULL ,  0x2040 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2040 , aName0x2040 , &IqLoopVqOutput0x2040 , NULL , NULL , 0x0000 },
/* Object 0x2050 */
{NULL , NULL ,  0x2050 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x2050 , aName0x2050 , &I2tOverloadAccum0x2050 , NULL , NULL , 0x0000 },
/* Object 0x5000 */
{NULL , NULL ,  0x5000 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5000 , aName0x5000 , &ControlAuthority0x5000 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5001 */
{NULL , NULL ,  0x5001 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5001 , aName0x5001 , &CANNodeAddress0x5001 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5002 */
{NULL , NULL ,  0x5002 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5002 , aName0x5002 , &CANControlTimeout0x5002 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5003 */
{NULL , NULL ,  0x5003 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5003 , aName0x5003 , &CANReceiveCounter0x5003 , NULL , NULL , 0x0000 },
/* Object 0x5004 */
{NULL , NULL ,  0x5004 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5004 , aName0x5004 , &CANFeedbackRequest0x5004 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5005 */
{NULL , NULL ,  0x5005 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5005 , aName0x5005 , &CANFeedbackPeriod0x5005 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5009 */
{NULL , NULL ,  0x5009 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5009 , aName0x5009 , &ParameterStoreStatus0x5009 , NULL , NULL , 0x0000 },
/* Object 0x500A */
{NULL , NULL ,  0x500A , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x500A , aName0x500A , &ParameterStoreCommand0x500A , NULL , PrmSscWrite , 0x0000 },
/* Object 0x500B */
{NULL , NULL ,  0x500B , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x500B , aName0x500B , &RestoreDefaultsCommand0x500B , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5010 */
{NULL , NULL ,  0x5010 , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5010 , aName0x5010 , &ElectricalAlignmentState0x5010 , NULL , NULL , 0x0000 },
/* Object 0x5011 */
{NULL , NULL ,  0x5011 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5011 , aName0x5011 , &ElectricalAngleOffset0x5011 , NULL , NULL , 0x0000 },
/* Object 0x5100 */
{NULL , NULL ,  0x5100 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5100 , aName0x5100 , &TrialMode0x5100 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5101 */
{NULL , NULL ,  0x5101 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5101 , aName0x5101 , &TrialControlCommand0x5101 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5102 */
{NULL , NULL ,  0x5102 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5102 , aName0x5102 , &TrialJogDirection0x5102 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5103 */
{NULL , NULL ,  0x5103 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5103 , aName0x5103 , &TrialHeartbeat0x5103 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5105 */
{NULL , NULL ,  0x5105 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5105 , aName0x5105 , &TrialJogTargetSpeed0x5105 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5106 */
{NULL , NULL ,  0x5106 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5106 , aName0x5106 , &TrialJogAccelerationTime0x5106 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5107 */
{NULL , NULL ,  0x5107 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5107 , aName0x5107 , &TrialJogDecelerationTime0x5107 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5108 */
{NULL , NULL ,  0x5108 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5108 , aName0x5108 , &TrialJogMaxSpeed0x5108 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5109 */
{NULL , NULL ,  0x5109 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5109 , aName0x5109 , &TrialPtpSpeed0x5109 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510A */
{NULL , NULL ,  0x510A , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510A , aName0x510A , &TrialPtpAccelerationTime0x510A , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510B */
{NULL , NULL ,  0x510B , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510B , aName0x510B , &TrialPtpDecelerationTime0x510B , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510C */
{NULL , NULL ,  0x510C , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510C , aName0x510C , &TrialInPositionWaitTime0x510C , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510D */
{NULL , NULL ,  0x510D , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510D , aName0x510D , &TrialPositionTarget10x510D , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510E */
{NULL , NULL ,  0x510E , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510E , aName0x510E , &TrialPositionTarget20x510E , NULL , PrmSscWrite , 0x0000 },
/* Object 0x510F */
{NULL , NULL ,  0x510F , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x510F , aName0x510F , &TrialCycleCount0x510F , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5110 */
{NULL , NULL ,  0x5110 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5110 , aName0x5110 , &TrialPtpTaskType0x5110 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5111 */
{NULL , NULL ,  0x5111 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5111 , aName0x5111 , &TrialPositionWindow0x5111 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5112 */
{NULL , NULL ,  0x5112 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5112 , aName0x5112 , &TrialInPositionStableTime0x5112 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5113 */
{NULL , NULL ,  0x5113 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5113 , aName0x5113 , &TrialVelocityWindow0x5113 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x5114 */
{NULL , NULL ,  0x5114 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5114 , aName0x5114 , &TrialStatus0x5114 , NULL , NULL , 0x0000 },
/* Object 0x5115 */
{NULL , NULL ,  0x5115 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5115 , aName0x5115 , &TrialActualEnable0x5115 , NULL , NULL , 0x0000 },
/* Object 0x5116 */
{NULL , NULL ,  0x5116 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5116 , aName0x5116 , &TrialCurrentTarget0x5116 , NULL , NULL , 0x0000 },
/* Object 0x5117 */
{NULL , NULL ,  0x5117 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5117 , aName0x5117 , &TrialRemainingCycles0x5117 , NULL , NULL , 0x0000 },
/* Object 0x5118 */
{NULL , NULL ,  0x5118 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5118 , aName0x5118 , &TrialError0x5118 , NULL , NULL , 0x0000 },
/* Object 0x5119 */
{NULL , NULL ,  0x5119 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x5119 , aName0x5119 , &TrialEncoderCalibrationMode0x5119 , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511A */
{NULL , NULL ,  0x511A , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511A , aName0x511A , &TrialEncoderSpiEnable0x511A , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511B */
{NULL , NULL ,  0x511B , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511B , aName0x511B , &TrialVfUd0x511B , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511C */
{NULL , NULL ,  0x511C , {DEFTYPE_REAL32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511C , aName0x511C , &TrialVfFrequency0x511C , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511D */
{NULL , NULL ,  0x511D , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511D , aName0x511D , &TrialVfUq0x511D , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511E */
{NULL , NULL ,  0x511E , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511E , aName0x511E , &TrialVfCommand0x511E , NULL , PrmSscWrite , 0x0000 },
/* Object 0x511F */
{NULL , NULL ,  0x511F , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x511F , aName0x511F , &CANTrialVfActual0x511F , NULL , NULL , 0x0000 },
/* Object 0x5200 */
{NULL , NULL ,  0x5200 , {DEFTYPE_RECORD , 4 | (OBJCODE_REC << 8)} , asEntryDesc0x5200 , aName0x5200 , &PositionLoopMonitor0x5200 , NULL , NULL , 0x0000 },
/* Object 0x5201 */
{NULL , NULL ,  0x5201 , {DEFTYPE_RECORD , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x5201 , aName0x5201 , &SpeedLoopMonitor0x5201 , NULL , NULL , 0x0000 },
/* Object 0x5202 */
{NULL , NULL ,  0x5202 , {DEFTYPE_RECORD , 4 | (OBJCODE_REC << 8)} , asEntryDesc0x5202 , aName0x5202 , &IdLoopMonitor0x5202 , NULL , NULL , 0x0000 },
/* Object 0x5203 */
{NULL , NULL ,  0x5203 , {DEFTYPE_RECORD , 4 | (OBJCODE_REC << 8)} , asEntryDesc0x5203 , aName0x5203 , &IqLoopMonitor0x5203 , NULL , NULL , 0x0000 },
/* Object 0x5204 */
{NULL , NULL ,  0x5204 , {DEFTYPE_RECORD , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x5204 , aName0x5204 , &TorqueControlMonitor0x5204 , NULL , NULL , 0x0000 },
/* Object 0x5205 */
{NULL , NULL ,  0x5205 , {DEFTYPE_RECORD , 5 | (OBJCODE_REC << 8)} , asEntryDesc0x5205 , aName0x5205 , &CurrentFeedbackMonitor0x5205 , NULL , NULL , 0x0000 },
/* Object 0x5206 */
{NULL , NULL ,  0x5206 , {DEFTYPE_RECORD , 4 | (OBJCODE_REC << 8)} , asEntryDesc0x5206 , aName0x5206 , &EncoderAngleMonitor0x5206 , NULL , NULL , 0x0000 },
/* Object 0x5207 */
{NULL , NULL ,  0x5207 , {DEFTYPE_RECORD , 6 | (OBJCODE_REC << 8)} , asEntryDesc0x5207 , aName0x5207 , &VoltageModulationMonitor0x5207 , NULL , NULL , 0x0000 },
/* Object 0x603F */
{NULL , NULL ,  0x603F , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x603F , aName0x603F , &ErrorCode0x603F , NULL , NULL , 0x0000 },
/* Object 0x6040 */
{NULL , NULL ,  0x6040 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6040 , aName0x6040 , &ControlWord0x6040 , NULL , NULL , 0x0000 },
/* Object 0x6041 */
{NULL , NULL ,  0x6041 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6041 , aName0x6041 , &Statusword0x6041 , NULL , NULL , 0x0000 },
/* Object 0x605A */
{NULL , NULL ,  0x605A , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x605A , aName0x605A , &QuickStopOptionCode0x605A , NULL , NULL , 0x0000 },
/* Object 0x605B */
{NULL , NULL ,  0x605B , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x605B , aName0x605B , &ShutdownOptionCode0x605B , NULL , NULL , 0x0000 },
/* Object 0x605C */
{NULL , NULL ,  0x605C , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x605C , aName0x605C , &DisableOperationOptionCode0x605C , NULL , NULL , 0x0000 },
/* Object 0x605D */
{NULL , NULL ,  0x605D , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x605D , aName0x605D , &HaltOptionCode0x605D , NULL , NULL , 0x0000 },
/* Object 0x605E */
{NULL , NULL ,  0x605E , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x605E , aName0x605E , &FaultReactionOptionCode0x605E , NULL , NULL , 0x0000 },
/* Object 0x6060 */
{NULL , NULL ,  0x6060 , {DEFTYPE_INTEGER8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6060 , aName0x6060 , &ModesOfOperation0x6060 , ModeRead , ModeWrite , 0x0000 },
/* Object 0x6061 */
{NULL , NULL ,  0x6061 , {DEFTYPE_INTEGER8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6061 , aName0x6061 , &ModesOfOperationDisplay0x6061 , ModeRead , NULL , 0x0000 },
/* Object 0x6062 */
{NULL , NULL ,  0x6062 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6062 , aName0x6062 , &PositionDemandValue0x6062 , NULL , NULL , 0x0000 },
/* Object 0x6063 */
{NULL , NULL ,  0x6063 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6063 , aName0x6063 , &PositionActualInternalValue0x6063 , NULL , NULL , 0x0000 },
/* Object 0x6064 */
{NULL , NULL ,  0x6064 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6064 , aName0x6064 , &PositionActualValue0x6064 , NULL , NULL , 0x0000 },
/* Object 0x6065 */
{NULL , NULL ,  0x6065 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6065 , aName0x6065 , &FollowingErrorWindow0x6065 , NULL , NULL , 0x0000 },
/* Object 0x6066 */
{NULL , NULL ,  0x6066 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6066 , aName0x6066 , &FollowingErrorTimeOut0x6066 , NULL , NULL , 0x0000 },
/* Object 0x6067 */
{NULL , NULL ,  0x6067 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6067 , aName0x6067 , &SubIndex0000x6067 , NULL , NULL , 0x0000 },
/* Object 0x6068 */
{NULL , NULL ,  0x6068 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6068 , aName0x6068 , &PositionWindowTime0x6068 , NULL , NULL , 0x0000 },
/* Object 0x606C */
{NULL , NULL ,  0x606C , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x606C , aName0x606C , &VelocityActualValue0x606C , NULL , NULL , 0x0000 },
/* Object 0x6071 */
{NULL , NULL ,  0x6071 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6071 , aName0x6071 , &TargetTorqueValue0x6071 , NULL , NULL , 0x0000 },
/* Object 0x6072 */
{NULL , NULL ,  0x6072 , {DEFTYPE_UNSIGNED16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6072 , aName0x6072 , &MaxTorque0x6072 , NULL , NULL , 0x0000 },
/* Object 0x6077 */
{NULL , NULL ,  0x6077 , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6077 , aName0x6077 , &TorqueActualValue0x6077 , NULL , NULL , 0x0000 },
/* Object 0x6078 */
{NULL , NULL ,  0x6078 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6078 , aName0x6078 , &CurrentActualValue0x6078 , NULL , NULL , 0x0000 },
/* Object 0x607A */
{NULL , NULL ,  0x607A , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x607A , aName0x607A , &TargetPosition0x607A , NULL , NULL , 0x0000 },
/* Object 0x607C */
{NULL , NULL ,  0x607C , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x607C , aName0x607C , &HomeOffset0x607C , NULL , NULL , 0x0000 },
/* Object 0x607D */
{NULL , NULL ,  0x607D , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x607D , aName0x607D , &SoftwarePositionLimit0x607D , NULL , NULL , 0x0000 },
/* Object 0x607E */
{NULL , NULL ,  0x607E , {DEFTYPE_UNSIGNED8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x607E , aName0x607E , &Polarity0x607E , NULL , PrmSscWrite , 0x0000 },
/* Object 0x607F */
{NULL , NULL ,  0x607F , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x607F , aName0x607F , &MaxProfileVelocity0x607F , NULL , NULL , 0x0000 },
/* Object 0x6080 */
{NULL , NULL ,  0x6080 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6080 , aName0x6080 , &MaxMotorSpeed0x6080 , NULL , NULL , 0x0000 },
/* Object 0x6081 */
{NULL , NULL ,  0x6081 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6081 , aName0x6081 , &ProfileVelocity0x6081 , NULL , NULL , 0x0000 },
/* Object 0x6083 */
{NULL , NULL ,  0x6083 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6083 , aName0x6083 , &ProfileAcceleration0x6083 , NULL , NULL , 0x0000 },
/* Object 0x6084 */
{NULL , NULL ,  0x6084 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6084 , aName0x6084 , &ProfileDeceleration0x6084 , NULL , NULL , 0x0000 },
/* Object 0x6085 */
{NULL , NULL ,  0x6085 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6085 , aName0x6085 , &QuickStopDeceleration0x6085 , NULL , NULL , 0x0000 },
/* Object 0x6098 */
{NULL , NULL ,  0x6098 , {DEFTYPE_INTEGER8 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6098 , aName0x6098 , &HomingMethod0x6098 , NULL , NULL , 0x0000 },
/* Object 0x6099 */
{NULL , NULL ,  0x6099 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x6099 , aName0x6099 , &HomingSpeeds0x6099 , NULL , NULL , 0x0000 },
/* Object 0x609A */
{NULL , NULL ,  0x609A , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x609A , aName0x609A , &HomingAcceleration0x609A , NULL , NULL , 0x0000 },
/* Object 0x60B2 */
{NULL , NULL ,  0x60B2 , {DEFTYPE_INTEGER16 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x60B2 , aName0x60B2 , &TorqueOffset0x60B2 , NULL , NULL , 0x0000 },
/* Object 0x60C2 */
{NULL , NULL ,  0x60C2 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0x60C2 , aName0x60C2 , &InterpolationTimePeriod0x60C2 , NULL , NULL , 0x0000 },
/* Object 0x60FC */
{NULL , NULL ,  0x60FC , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x60FC , aName0x60FC , &PositionDemandInternalValue0x60FC , NULL , NULL , 0x0000 },
/* Object 0x60FF */
{NULL , NULL ,  0x60FF , {DEFTYPE_INTEGER32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x60FF , aName0x60FF , &TargetVelocity0x60FF , NULL , NULL , 0x0000 },
/* Object 0x6502 */
{NULL , NULL ,  0x6502 , {DEFTYPE_UNSIGNED32 , 0 | (OBJCODE_VAR << 8)} , &sEntryDesc0x6502 , aName0x6502 , &SupportedDriveModes0x6502 , NULL , NULL , 0x0000 },
/* Object 0xF000 */
{NULL , NULL ,  0xF000 , {DEFTYPE_RECORD , 2 | (OBJCODE_REC << 8)} , asEntryDesc0xF000 , aName0xF000 , &ModularDeviceProfile0xF000 , NULL , NULL , 0x0000 },
/* Object 0xF010 */
{NULL , NULL ,  0xF010 , {DEFTYPE_UNSIGNED32 , 1 | (OBJCODE_ARR << 8)} , asEntryDesc0xF010 , aName0xF010 , &ModuleProfileList0xF010 , NULL , NULL , 0x0000 },
{NULL,NULL, 0xFFFF, {0, 0}, NULL, NULL, NULL, NULL}};
#endif    //#ifdef _OBJD_

#undef PROTO

/** @}*/
#define _DEXA_SERVO_DRIVE_OBJECTS_H_
