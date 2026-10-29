/* Production SSC dictionary/SDO/PDO/CAN adapters, without hardware initialization. */
#include "cia402appl.h"
#include "coeappl.h"
#include "ecatslv.h"
#include "applInterface.h"
#include "PrmControl.h"
#include "PrmSsc.h"
#include "h02_app/f_funcCode.h"
#include "h02_app/motor_ctrl.h"
#include <stdio.h>
#include <string.h>
static unsigned checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; printf("FAIL %u: %s\n", (unsigned)__LINE__, #x); } } while(0)
static UINT8 Write(UINT16 index, UINT8 sub, UINT32 size, UINT16 *data)
{ return OBJ_Write(index,sub,size,OBJ_GetObjectHandle(index),data,FALSE); }
int main(void)
{
    UINT16 i, inSize=0, outSize=0, mask=0;
    UINT16 data[34]={0}, readback[34]={0};
    PRM_ACCESS_VALUE value;
    FC_VALUE canValue;
    UINT32 position;
    CHECK(COE_ObjDictionaryInit()==0);
    CHECK(CiA402_Init()==0);
    nAlStatus=STATE_PREOP;
    Motor0_stcRunPar.u8Status=MOTOR_STOP;
    CHECK(PrmTblCount==138);
    CHECK(OBJ_GetObjectHandle(0x10F0)==NULL);
    for(i=0;i<PrmTblCount;i++)
    {
        const PRM_ATTR_T *attr=PrmTbl[i].Attribute;
        OBJCONST TOBJECT OBJMEM *obj=OBJ_GetObjectHandle(attr->Index);
        CHECK(obj!=NULL);
        CHECK(PrmAccessGetByNo(i)==attr);
        CHECK(PrmControlReadByNo(i,value.Bytes,attr->DataLength,NULL)==PRM_ACCESS_OK);
    }
    CHECK(OBJ_Read(0x100A,0,5,OBJ_GetObjectHandle(0x100A),readback,FALSE)==0);
    CHECK(memcmp(readback,"0.0.5",5)==0);
    data[0]=8;
    ModesOfOperationDisplay0x6061=99;
    CHECK(Write(0x6060,0,1,data)==0 && ModesOfOperation0x6060==8);
    CHECK(ModesOfOperationDisplay0x6061==99);
    data[0]=4;
    CHECK(Write(0x6060,0,1,data)==ABORTIDX_VALUE_EXCEEDED && ModesOfOperation0x6060==8);
    CHECK(Write(0x6041,0,2,data)==ABORTIDX_READ_ONLY_ENTRY);
    CHECK(PrmSscWrite(0x2030,0,4,NULL,FALSE)==ABORTIDX_PARAM_LENGTH_ERROR);
    CHECK(PrmSscWrite(0x2030,1,4,data,FALSE)==ABORTIDX_SUBINDEX_NOT_EXISTING);
    CHECK(Write(0x2030,0,2,data)==ABORTIDX_PARAM_LENGTH_ERROR);
    position=(UINT32)SpeedLoopKp0x2030;
    CHECK(Write(0x2030,0,4,data)==ABORTIDX_UNSUPPORTED_ACCESS);
    CHECK((UINT32)SpeedLoopKp0x2030==position);
    data[0]=2;
    CHECK(Write(0x2010,0,4,data)==ABORTIDX_VALUE_EXCEEDED);
    CHECK(Write(0x2013,0,1,data)==ABORTIDX_VALUE_EXCEEDED);
    CHECK(Write(0x2018,0,1,data)==ABORTIDX_VALUE_EXCEEDED);
    data[0]=0x80;
    CHECK(Write(0x607E,0,1,data)==0 && Polarity0x607E==0x80);
    canValue.s16=9;
    CHECK(Fc_Write(FC_ID_E6_08,&canValue)==FC_OK && ModesOfOperation0x6060==9);
    CHECK(ModesOfOperationDisplay0x6061==99);
    CHECK(Fc_Read(FC_ID_E6_08,&canValue)==FC_OK && canValue.s16==9);
    canValue.s16=300;
    CHECK(Fc_Write(FC_ID_E6_08,&canValue)==FC_ERR_RANGE && ModesOfOperation0x6060==9);
    canValue.u16=1234;
    FollowingErrorTimeOut0x6066=0x12345678;
    CHECK(Fc_Write(FC_ID_E6_0E,&canValue)==FC_OK && FollowingErrorTimeOut0x6066==1234);
    TorqueActualValue0x6077=-234;
    CHECK(Fc_Read(FC_ID_E6_14,&canValue)==FC_OK && canValue.s16==-234);
    TorqueActualValue0x6077=40000;
    CHECK(Fc_Read(FC_ID_E6_14,&canValue)==FC_ERR_RANGE);
    CHECK(APPL_GenerateMapping(&inSize,&outSize)==0 && inSize==8 && outSize==8);
    CHECK(APPL_StartInputHandler(&mask)==0);
    memset(data,0,sizeof(data)); data[0]=6; data[1]=0x5678; data[2]=0x1234;
    APPL_OutputMapping(data);
    CHECK(ControlWord0x6040==6 && TargetPosition0x607A==0x12345678);
    Statusword0x6041=0x4321; PositionActualValue0x6064=-123456;
    memset(readback,0xAA,sizeof(readback)); APPL_InputMapping(readback);
    CHECK(readback[0]==0x4321);
    memcpy(&position,(UINT8 *)readback+2,4);
    CHECK(position==(UINT32)-123456 && readback[3]==0 && readback[4]==0xAAAA);
    {
        OBJCONST TOBJECT OBJMEM *map=OBJ_GetObjectHandle(0x1601);
        UINT32 forbidden=0x50000010;
        memcpy((UINT8 *)map->pVarPtr+OBJ_GetEntryOffset(1,map)/8,&forbidden,4);
        CHECK(APPL_StartInputHandler(&mask)==ALSTATUSCODE_INVALIDOUTPUTMAPPING);
    }
    fc_controlAuthority=1;
    SscLegacySnapshot_Update();
    CHECK(ControlAuthority0x5000==1);
    printf("SSC_MIGRATION_TESTS checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
