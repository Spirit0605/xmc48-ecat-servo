/* 对象字典、SDO、PDO 和公共参数服务测试；不初始化硬件。 */
#include "cia402appl.h"
#include "coeappl.h"
#include "ecatslv.h"
#include "applInterface.h"
#include "PrmControl.h"
#include "PrmSsc.h"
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
    UINT32 position;
    CHECK(COE_ObjDictionaryInit()==0);
    CHECK(CiA402_Init()==0);
    nAlStatus=STATE_PREOP;
    Motor0_stcRunPar.u8Status=MOTOR_STOP;
    CHECK(PrmTblCount==PRM_NUMBER_COUNT);
    CHECK(OBJ_GetObjectHandle(0x10F0)!=NULL);
    for(i=0;i<PrmTblCount;i++)
    {
        const PRM_ATTR_T *attr=PrmTbl[i].Attribute;
        OBJCONST TOBJECT OBJMEM *obj=OBJ_GetObjectHandle(attr->Index);
        CHECK(obj!=NULL);
        CHECK(PrmAccessGetByNo(i)==attr);
        CHECK(PrmControlReadByNo(i,value.Bytes,attr->DataLength,NULL)==PRM_ACCESS_OK);
    }
    CHECK(OBJ_Read(0x100A,0,5,OBJ_GetObjectHandle(0x100A),readback,FALSE)==0);
    CHECK(memcmp(readback,DEVICE_SW_VERSION,5)==0);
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
    CHECK(OBJ_GetObjectHandle(0x2013)->Write==NULL);
    /* 直接通过 Prm 编号访问参数，不经过旧 CAN 功能码。 */
    data[0]=0x80;
    CHECK(Write(0x607E,0,1,data)==0 && Polarity0x607E==0x80);
    {
        const PRM_ATTR_T *mode=PrmAccessFind(0x6060,0);
        const PRM_ATTR_T *authority=PrmAccessFind(0x5000,0);
        UINT16 source=2;
        CHECK(mode!=NULL && authority!=NULL);
        if(mode && authority)
        {
            CHECK(PrmControlReadByNo(mode->ParamNo,value.Bytes,mode->DataLength,NULL)==PRM_ACCESS_OK);
            CHECK(value.Bytes[0]==8 && ModesOfOperationDisplay0x6061==99);
            CHECK(PrmControlWriteByNo(authority->ParamNo,&source,sizeof(source),&ControlAuthority0x5000)==PRM_ACCESS_OK);
            CHECK(ControlAuthority0x5000==2);
        }
    }
    FollowingErrorTimeOut0x6066=0x12345678;
    CHECK(PrmControlRead(0x6066,0,&position,sizeof(position),NULL)==PRM_ACCESS_OK);
    CHECK(position==0x12345678);
    {
        /* 明确选择 8 字节 CSP 测试配置，不假定生产 XML 的默认分配。 */
        OBJCONST TOBJECT OBJMEM *assignment;
        UINT16 count = 1U, mapping = 0x1601U;
        assignment = OBJ_GetObjectHandle(0x1C12);
        memcpy(assignment->pVarPtr, &count, 2U);
        memcpy((UINT8 *)assignment->pVarPtr + OBJ_GetEntryOffset(1, assignment)/8U, &mapping, 2U);
        mapping = 0x1A01U;
        assignment = OBJ_GetObjectHandle(0x1C13);
        memcpy(assignment->pVarPtr, &count, 2U);
        memcpy((UINT8 *)assignment->pVarPtr + OBJ_GetEntryOffset(1, assignment)/8U, &mapping, 2U);
    }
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
    ControlAuthority0x5000=2;
    SscLegacySnapshot_Update();
    CHECK(ControlAuthority0x5000==2);
    printf("SSC_MIGRATION_TESTS checks=%u failures=%u\n",checks,failures);
    return failures?1:0;
}
