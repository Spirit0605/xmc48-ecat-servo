/*
 * 两份参数记录各占 512 字节：0x0900..0x0AFF、0x0B00..0x0CFF。
 * 格式按字节编码，不把编译器结构体直接写入 EEPROM：
 *   0 Magic:u32，4 Format:u16，6 Count:u16，8 Layout:u32，
 *   12 Generation:u32，16 DataBytes:u16，18 Reserved:u16，20 CRC32:u32，
 *   24 起为按 eepromIndex 排列的参数值。CRC 覆盖整份记录，CRC 字段按零计算。
 * Layout 同时核对参数库版本、产品身份及全部保存项定义，防止错版本恢复。
 */
#include "PrmStore.h"
#include "PrmDeviceInfo.h"
#include "cia402appl.h"
#include "objdef.h"
#include "E_EEPROM_XMC4/e_eeprom_xmc4.h"
#include <string.h>

#define PRM_STORE_MAGIC          0x314D5250UL /* 按字节存放 ASCII "PRM1"。 */
#define PRM_STORE_FORMAT         1U
#define PRM_STORE_HEADER_BYTES   24U
#define PRM_STORE_CRC_OFFSET     20U
#define PRM_STORE_MAX_ENTRIES    64U
#define PRM_STORE_NO_SLOT        2U

#if (PRM_STORE_BASE_OFFSET + PRM_STORE_SLOT_COUNT * PRM_STORE_SLOT_BYTES) >= E_EEPROM_XMC4_DATA_BLOCK_SIZE
#error PrmStore_region_exceeds_EEPROM_capacity
#endif

typedef struct
{
    const PRM_ATTR_T *Attribute;
    UINT16 Offset;
} PRM_STORE_ENTRY;

static PRM_STORE_BACKEND StoreBackend;
static PRM_STORE_ENTRY StoreEntries[PRM_STORE_MAX_ENTRIES];
static UINT16 StoreCount, StoreDataBytes, StoreStatus;
static PRM_STORE_STATE StoreState = PRM_STORE_INITIALIZING;
static PRM_STORE_ERROR StoreError, StoreValidationError;
static UINT32 StoreLayout;
static UINT8 StoreActiveSlot = PRM_STORE_NO_SLOT;
static UINT8 StoreTarget;
static BOOL StoreReady, StoreRecovered, StoreSkipCommit, StoreWriteRam, StoreRamChanged;
static PRM_ACCESS StoreRequestAccess;
static PRM_ACCESS_VALUE StoreRequestValue, StoreOldValue;
static PRM_STORE_CHECK StoreRequestCheck;
static PRM_ACCESS_STATUS StoreResult;
static UINT8 StoreImage[PRM_STORE_SLOT_BYTES];
static UINT8 StoreCandidate[PRM_STORE_SLOT_BYTES];
static UINT8 StorePreviousSlot[PRM_STORE_SLOT_BYTES];
static UINT8 StoreVerify[PRM_STORE_SLOT_BYTES];
static const PRM_ACCESS_CONTEXT StoreContext = { &LocalAxes[0], NULL, NULL };

static UINT16 storeGet16(const UINT8 *Data)
{
    return (UINT16)((UINT16)Data[0] | ((UINT16)Data[1] << 8));
}

static UINT32 storeGet32(const UINT8 *Data)
{
    return (UINT32)Data[0] | ((UINT32)Data[1] << 8) |
           ((UINT32)Data[2] << 16) | ((UINT32)Data[3] << 24);
}

static void storePut16(UINT8 *Data, UINT16 Value)
{
    Data[0] = (UINT8)Value;
    Data[1] = (UINT8)(Value >> 8);
}

static void storePut32(UINT8 *Data, UINT32 Value)
{
    UINT8 Position;
    for (Position = 0U; Position < 4U; ++Position)
    {
        Data[Position] = (UINT8)(Value >> (8U * Position));
    }
}

static UINT32 storeCrcByte(UINT32 Crc, UINT8 Byte)
{
    UINT8 Bit;
    Crc ^= Byte;
    for (Bit = 0U; Bit < 8U; ++Bit)
    {
        Crc = (Crc >> 1) ^ ((Crc & 1U) ? 0xEDB88320UL : 0U);
    }
    return Crc;
}

static UINT32 storeImageCrc(const UINT8 *Image)
{
    UINT32 Crc = 0xFFFFFFFFUL;
    UINT16 Position;
    for (Position = 0U; Position < PRM_STORE_SLOT_BYTES; ++Position)
    {
        Crc = storeCrcByte(Crc, (Position >= PRM_STORE_CRC_OFFSET &&
                             Position < PRM_STORE_CRC_OFFSET + 4U) ? 0U : Image[Position]);
    }
    return Crc ^ 0xFFFFFFFFUL;
}

static void storeSetStatus(PRM_STORE_STATE State, PRM_STORE_ERROR Error)
{
    StoreState = State;
    StoreError = Error;
    StoreStatus = (UINT16)((UINT16)State | ((UINT16)Error << PRM_STORE_ERROR_SHIFT) |
        (StoreActiveSlot != PRM_STORE_NO_SLOT ? PRM_STORE_HAS_RECORD : 0U) |
        (StoreRecovered ? PRM_STORE_RECOVERED_RECORD : 0U));
    ParameterStoreStatus0x5009 = StoreStatus;
}

static BOOL storeReadEeprom(void *Context, UINT16 Offset, UINT8 *Data, UINT16 Length)
{
    (void)Context;
    E_EEPROM_XMC4_ReadArray(Offset, Data, Length);
    return TRUE;
}

static BOOL storeWriteEeprom(void *Context, UINT16 Offset, const UINT8 *Data, UINT16 Length)
{
    (void)Context;
    /* 此驱动的 false 表示“内容没变化”，不是写入失败。 */
    (void)E_EEPROM_XMC4_WriteArray(Offset, Data, Length);
    return TRUE;
}

static BOOL storeCommitEeprom(void *Context)
{
    E_EEPROM_XMC4_STATUS_t Result;
    (void)Context;
    /* 调用方先检查停机；此处直接调用 EEPROM 驱动。 */
    Result = E_EEPROM_XMC4_UpdateFlashContents();
    return Result == E_EEPROM_XMC4_STATUS_OK;
}

static BOOL storeRead(UINT8 Slot, UINT8 *Data)
{
    return StoreBackend.Read(StoreBackend.Context,
        (UINT16)(PRM_STORE_BASE_OFFSET + Slot * PRM_STORE_SLOT_BYTES), Data, PRM_STORE_SLOT_BYTES);
}

static BOOL storeWrite(UINT8 Slot, const UINT8 *Data)
{
    return StoreBackend.Write(StoreBackend.Context,
        (UINT16)(PRM_STORE_BASE_OFFSET + Slot * PRM_STORE_SLOT_BYTES), Data, PRM_STORE_SLOT_BYTES);
}

/* 查保存项的对象地址，检查生成表与 SSC 字典确实指向同一个变量。 */
static PRM_ACCESS_STATUS storeAccess(const PRM_ATTR_T *Attribute, PRM_ACCESS *Access)
{
    OBJCONST TOBJECT OBJMEM *Object = OBJ_GetObjectHandle(Attribute->Index);
    OBJCONST TSDOINFOENTRYDESC OBJMEM *Entry;
    UINT32 Bits;
    if (Object == NULL || Object->pVarPtr == NULL)
    {
        return PRM_ACCESS_NOT_FOUND;
    }
    Entry = OBJ_GetEntryDesc(Object, Attribute->SubIndex);
    Bits = OBJ_GetEntryOffset(Attribute->SubIndex, Object);
    if (Entry == NULL || Entry->DataType != Attribute->DataType ||
        Entry->BitLength != (UINT32)Attribute->DataLength * 8U || (Bits & 7U) != 0U)
    {
        return PRM_ACCESS_TYPE;
    }
    Access->Attribute = Attribute;
    Access->Context = &StoreContext;
    Access->ExpectedRam = (const UINT8 *)Object->pVarPtr + Bits / 8U;
    Access->ArrayIdx = 0U;
    return PRM_ACCESS_OK;
}

static const UINT8 *storeValue(const UINT8 *Image, UINT16 Index, UINT8 SubIndex)
{
    UINT16 Position;
    for (Position = 0U; Position < StoreCount; ++Position)
    {
        const PRM_ATTR_T *Attribute = StoreEntries[Position].Attribute;
        if (Attribute->Index == Index && Attribute->SubIndex == SubIndex)
        {
            return Image + StoreEntries[Position].Offset;
        }
    }
    return NULL;
}

/* 一份记录要整体有效；不能只检查准备修改的那个参数。 */
static BOOL storeValuesValid(const UINT8 *Image)
{
    UINT16 Position;
    const UINT8 *Minimum;
    const UINT8 *Maximum;
    const UINT8 *Authority;
    INT32 MinimumValue, MaximumValue;
    StoreValidationError = PRM_STORE_ERROR_NONE;
    for (Position = 0U; Position < StoreCount; ++Position)
    {
        const PRM_ATTR_T *Attribute = StoreEntries[Position].Attribute;
        if (PrmAccessCheck(Attribute, Image + StoreEntries[Position].Offset,
                           Attribute->DataLength) != PRM_ACCESS_OK)
        {
            StoreValidationError = PRM_STORE_ERROR_CANDIDATE_RANGE;
            return FALSE;
        }
    }
    Authority = storeValue(Image, 0x5000U, 0U);
    if (Authority != NULL && (storeGet16(Authority) > 2U || storeGet16(Authority) == 1U))
    {
        StoreValidationError = PRM_STORE_ERROR_CANDIDATE_AUTHORITY;
        return FALSE;
    }
    Minimum = storeValue(Image, 0x607DU, 1U);
    Maximum = storeValue(Image, 0x607DU, 2U);
    if (Minimum != NULL && Maximum != NULL)
    {
        memcpy(&MinimumValue, Minimum, sizeof(MinimumValue));
        memcpy(&MaximumValue, Maximum, sizeof(MaximumValue));
        if (MinimumValue > MaximumValue)
        {
            StoreValidationError = PRM_STORE_ERROR_CANDIDATE_LIMIT;
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL storeBuildLayout(void)
{
    UINT16 Number, Position, Offset = PRM_STORE_HEADER_BYTES;
    UINT16 Type, VersionLength;
    UINT8 Version[PRM_ACCESS_MAX_LENGTH], Definition[24];
    UINT32 Crc = 0xFFFFFFFFUL;
    PRM_ACCESS Access;
    PRM_ACCESS_VALUE Value;
    memset(StoreEntries, 0, sizeof(StoreEntries));
    memset(StoreImage, 0xFF, sizeof(StoreImage));
    StoreCount = 0U;
    for (Number = 0U; Number < PrmTblCount; ++Number)
    {
        const PRM_ATTR_T *Attribute = PrmAccessGetByNo(Number);
        if (Attribute == NULL)
        {
            return FALSE;
        }
        if (Attribute->eepromIndex == PRM_EEPROM_INDEX_NONE)
        {
            continue;
        }
        if (Attribute->eepromIndex >= PRM_STORE_MAX_ENTRIES || Attribute->ReadOnly ||
            Attribute->NeedReboot || StoreEntries[Attribute->eepromIndex].Attribute != NULL)
        {
            return FALSE;
        }
        StoreEntries[Attribute->eepromIndex].Attribute = Attribute;
        ++StoreCount;
    }
    if (StoreCount == 0U || PrmDeviceInfoRead(0x2000U, 1U, &Type, Version,
        sizeof(Version), &VersionLength) != PRM_ACCESS_OK)
    {
        return FALSE;
    }
    for (Position = 0U; Position < VersionLength; ++Position)
    {
        Crc = storeCrcByte(Crc, Version[Position]);
    }
    /* 产品身份也参与匹配；不把一个产品的镜像用在另一个产品上。 */
    for (Number = 1U; Number <= 2U; ++Number)
    {
        if (PrmDeviceInfoRead(0x1018U, (UINT8)Number, &Type, Version,
            sizeof(Version), &VersionLength) != PRM_ACCESS_OK)
        {
            return FALSE;
        }
        for (Position = 0U; Position < VersionLength; ++Position)
        {
            Crc = storeCrcByte(Crc, Version[Position]);
        }
    }
    for (Number = 0U; Number < StoreCount; ++Number)
    {
        const PRM_ATTR_T *Attribute = StoreEntries[Number].Attribute;
        if (Attribute == NULL || Attribute->DataLength == 0U ||
            Attribute->DataLength > PRM_ACCESS_MAX_LENGTH ||
            (UINT32)Offset + Attribute->DataLength > PRM_STORE_SLOT_BYTES ||
            storeAccess(Attribute, &Access) != PRM_ACCESS_OK ||
            PrmAccessRead(&Access, Value.Bytes, Attribute->DataLength) != PRM_ACCESS_OK)
        {
            return FALSE;
        }
        StoreEntries[Number].Offset = Offset;
        /* 无旧记录时，以生成表默认值建立基础，不夹带其他未保存 RAM 修改。 */
        if (Attribute->DataType == DEFTYPE_VISIBLESTRING)
        {
            if (Attribute->DefaultValue.String == NULL)
            {
                return FALSE;
            }
            memcpy(StoreImage + Offset, Attribute->DefaultValue.String, Attribute->DataLength);
        }
        else
        {
            if (Attribute->DataLength > sizeof(Attribute->DefaultValue.Integer))
            {
                return FALSE;
            }
            memcpy(StoreImage + Offset, &Attribute->DefaultValue.Integer, Attribute->DataLength);
        }
        memset(Definition, 0, sizeof(Definition));
        storePut16(Definition, Attribute->ParamNo);
        storePut16(Definition + 2U, Attribute->Index);
        Definition[4] = Attribute->SubIndex;
        Definition[5] = (UINT8)((Attribute->Sign ? 1U : 0U) |
            (Attribute->WritableStop ? 2U : 0U) | (Attribute->NeedReboot ? 4U : 0U));
        storePut16(Definition + 6U, Attribute->DataType);
        storePut16(Definition + 8U, Attribute->DataLength);
        storePut16(Definition + 10U, Attribute->eepromIndex);
        storePut32(Definition + 12U, (UINT32)Attribute->LowerLimit);
        storePut32(Definition + 16U, (UINT32)Attribute->UpperLimit);
        for (Position = 0U; Position < sizeof(Definition); ++Position)
        {
            Crc = storeCrcByte(Crc, Definition[Position]);
        }
        for (Position = 0U; Position < Attribute->DataLength; ++Position)
        {
            Crc = storeCrcByte(Crc, StoreImage[Offset + Position]);
        }
        Offset = (UINT16)(Offset + Attribute->DataLength);
    }
    StoreLayout = Crc ^ 0xFFFFFFFFUL;
    StoreDataBytes = (UINT16)(Offset - PRM_STORE_HEADER_BYTES);
    storePut32(StoreImage, PRM_STORE_MAGIC);
    storePut16(StoreImage + 4U, PRM_STORE_FORMAT);
    storePut16(StoreImage + 6U, StoreCount);
    storePut32(StoreImage + 8U, StoreLayout);
    storePut32(StoreImage + 12U, 0U);
    storePut16(StoreImage + 16U, StoreDataBytes);
    storePut16(StoreImage + 18U, 0U);
    storePut32(StoreImage + PRM_STORE_CRC_OFFSET, storeImageCrc(StoreImage));
    return storeValuesValid(StoreImage);
}

/* 0 空白，1 有效，2 损坏，3 格式或版本不匹配。 */
static UINT8 storeImageKind(const UINT8 *Image)
{
    UINT16 Position;
    BOOL Zero = TRUE, Erased = TRUE;
    for (Position = 0U; Position < PRM_STORE_SLOT_BYTES; ++Position)
    {
        Zero = Zero && Image[Position] == 0U;
        Erased = Erased && Image[Position] == 0xFFU;
    }
    if (Zero || Erased)
    {
        return 0U;
    }
    if (storeGet32(Image + PRM_STORE_CRC_OFFSET) != storeImageCrc(Image))
    {
        return 2U;
    }
    if (storeGet32(Image) != PRM_STORE_MAGIC || storeGet16(Image + 4U) != PRM_STORE_FORMAT ||
        storeGet16(Image + 6U) != StoreCount || storeGet32(Image + 8U) != StoreLayout ||
        storeGet16(Image + 16U) != StoreDataBytes || storeGet16(Image + 18U) != 0U)
    {
        return 3U;
    }
    return storeValuesValid(Image) ? 1U : 2U;
}

/* 先备份并检查所有地址，再整组恢复；失败时尝试还原原 RAM 和计算状态。 */
static BOOL storeRestore(void)
{
    UINT16 Position, Loaded = 0U;
    PRM_ACCESS Access;
    BOOL Success = TRUE;
    for (Position = 0U; Position < StoreCount; ++Position)
    {
        const PRM_STORE_ENTRY *Entry = StoreEntries + Position;
        if (storeAccess(Entry->Attribute, &Access) != PRM_ACCESS_OK ||
            PrmAccessRead(&Access, StorePreviousSlot + Entry->Offset,
                          Entry->Attribute->DataLength) != PRM_ACCESS_OK)
        {
            return FALSE;
        }
    }
    for (Position = 0U; Position < StoreCount; ++Position)
    {
        const PRM_STORE_ENTRY *Entry = StoreEntries + Position;
        if (storeAccess(Entry->Attribute, &Access) != PRM_ACCESS_OK ||
            PrmAccessLoad(&Access, StoreImage + Entry->Offset,
                          Entry->Attribute->DataLength) != PRM_ACCESS_OK)
        {
            Success = FALSE;
            break;
        }
        ++Loaded;
    }
    if (Success)
    {
        for (Position = 0U; Position < StoreCount; ++Position)
        {
            if (storeAccess(StoreEntries[Position].Attribute, &Access) != PRM_ACCESS_OK ||
                PrmAccessInitialize(&Access) != PRM_ACCESS_OK)
            {
                Success = FALSE;
                break;
            }
        }
    }
    if (!Success)
    {
        for (Position = 0U; Position < Loaded; ++Position)
        {
            const PRM_STORE_ENTRY *Entry = StoreEntries + Position;
            if (storeAccess(Entry->Attribute, &Access) == PRM_ACCESS_OK)
            {
                (void)PrmAccessLoad(&Access, StorePreviousSlot + Entry->Offset,
                                    Entry->Attribute->DataLength);
            }
        }
        for (Position = 0U; Position < Loaded; ++Position)
        {
            if (storeAccess(StoreEntries[Position].Attribute, &Access) == PRM_ACCESS_OK)
            {
                (void)PrmAccessInitialize(&Access);
            }
        }
    }
    return Success;
}

PRM_ACCESS_STATUS PrmStoreInitialize(const PRM_STORE_BACKEND *Backend)
{
    UINT8 First, Second, Selected;
    UINT32 Difference;
    StoreReady = FALSE;
    StoreRecovered = FALSE;
    StoreRamChanged = FALSE;
    StoreRequestCheck = NULL;
    StoreActiveSlot = PRM_STORE_NO_SLOT;
    ParameterStoreCommand0x500A = 0U;
    StoreResult = PRM_ACCESS_STORAGE;
    storeSetStatus(PRM_STORE_INITIALIZING, PRM_STORE_ERROR_NONE);
    if (Backend == NULL)
    {
        StoreBackend.Context = NULL;
        StoreBackend.Capacity = E_EEPROM_XMC4_DATA_BLOCK_SIZE;
        StoreBackend.Read = storeReadEeprom;
        StoreBackend.Write = storeWriteEeprom;
        StoreBackend.Commit = storeCommitEeprom;
    }
    else
    {
        StoreBackend = *Backend;
    }
    if (StoreBackend.Read == NULL || StoreBackend.Write == NULL || StoreBackend.Commit == NULL ||
        StoreBackend.Capacity < PRM_STORE_BASE_OFFSET + PRM_STORE_SLOT_COUNT * PRM_STORE_SLOT_BYTES ||
        !storeBuildLayout() || !storeRead(0U, StoreCandidate) || !storeRead(1U, StorePreviousSlot))
    {
        storeSetStatus(PRM_STORE_FAULT, PRM_STORE_ERROR_BACKEND);
        return PRM_ACCESS_STORAGE;
    }
    First = storeImageKind(StoreCandidate);
    Second = storeImageKind(StorePreviousSlot);
    if (First == 0U && Second == 0U)
    {
        StoreReady = TRUE;
        StoreResult = PRM_ACCESS_OK;
        storeSetStatus(PRM_STORE_READY, PRM_STORE_ERROR_NONE);
        return PRM_ACCESS_OK;
    }
    if (First != 1U && Second != 1U)
    {
        storeSetStatus(PRM_STORE_FAULT, (First == 3U || Second == 3U) ?
            PRM_STORE_ERROR_INCOMPATIBLE : PRM_STORE_ERROR_CORRUPT);
        return PRM_ACCESS_STORAGE;
    }
    Selected = First == 1U ? 0U : 1U;
    if (First == 1U && Second == 1U)
    {
        Difference = storeGet32(StorePreviousSlot + 12U) - storeGet32(StoreCandidate + 12U);
        if ((Difference == 0U && memcmp(StoreCandidate, StorePreviousSlot, PRM_STORE_SLOT_BYTES) != 0) ||
            Difference == 0x80000000UL)
        {
            storeSetStatus(PRM_STORE_FAULT, PRM_STORE_ERROR_CORRUPT);
            return PRM_ACCESS_STORAGE;
        }
        if (Difference != 0U && Difference < 0x80000000UL)
        {
            Selected = 1U;
        }
    }
    memcpy(StoreImage, Selected == 0U ? StoreCandidate : StorePreviousSlot, PRM_STORE_SLOT_BYTES);
    StoreActiveSlot = Selected;
    StoreRecovered = First > 1U || Second > 1U;
    if (!storeRestore())
    {
        storeSetStatus(PRM_STORE_FAULT, PRM_STORE_ERROR_RESTORE);
        return PRM_ACCESS_ROLLBACK;
    }
    StoreReady = TRUE;
    StoreResult = PRM_ACCESS_OK;
    storeSetStatus(PRM_STORE_READY, PRM_STORE_ERROR_NONE);
    return PRM_ACCESS_OK;
}

BOOL PrmStoreIsReady(void)
{
    return StoreReady;
}

BOOL PrmStoreIsBusy(void)
{
    return StoreState == PRM_STORE_CHECKING || StoreState == PRM_STORE_WRITING ||
           StoreState == PRM_STORE_VERIFYING;
}

UINT16 PrmStoreGetStatus(void)
{
    return StoreStatus;
}

PRM_STORE_STATE PrmStoreGetState(void)
{
    return StoreState;
}

PRM_STORE_ERROR PrmStoreGetError(void)
{
    return StoreError;
}

/* 请求错误不破坏正在执行的事务或已经锁存的存储故障。 */
static PRM_ACCESS_STATUS storeReject(PRM_ACCESS_STATUS Result, PRM_STORE_ERROR Error)
{
    if (!PrmStoreIsBusy() && StoreReady)
    {
        StoreResult = Result;
        storeSetStatus(PRM_STORE_REJECTED, Error);
    }
    return Result;
}

/* 保存后端出错时关掉保存能力；恢复 RAM 失败也必须作为故障保留。 */
static void storeFinishFailure(PRM_ACCESS_STATUS Result, PRM_STORE_ERROR Error, BOOL StorageFault)
{
    if (StoreRamChanged)
    {
        if (PrmAccessWrite(&StoreRequestAccess, StoreOldValue.Bytes,
                          StoreRequestAccess.Attribute->DataLength) != PRM_ACCESS_OK)
        {
            Result = PRM_ACCESS_ROLLBACK;
            Error = PRM_STORE_ERROR_RESTORE;
            StorageFault = TRUE;
        }
        StoreRamChanged = FALSE;
    }
    if (StorageFault)
    {
        StoreReady = FALSE;
    }
    StoreResult = Result;
    storeSetStatus(StorageFault ? PRM_STORE_FAULT : PRM_STORE_REJECTED, Error);
}

/* 无旧记录时，其他项取生成表默认值；有旧记录时，其他项保持已保存值。 */
static PRM_ACCESS_STATUS storePrepare(void)
{
    const PRM_ATTR_T *Attribute = StoreRequestAccess.Attribute;
    const PRM_STORE_ENTRY *Entry = StoreEntries + Attribute->eepromIndex;
    memcpy(StoreCandidate, StoreImage, sizeof(StoreCandidate));
    memcpy(StoreCandidate + Entry->Offset, StoreRequestValue.Bytes, Attribute->DataLength);
    if (!storeValuesValid(StoreCandidate))
    {
        return PRM_ACCESS_CONDITION;
    }
    StoreSkipCommit = StoreActiveSlot != PRM_STORE_NO_SLOT &&
        memcmp(StoreCandidate, StoreImage, sizeof(StoreCandidate)) == 0;
    if (!StoreSkipCommit)
    {
        storePut32(StoreCandidate + 12U, storeGet32(StoreImage + 12U) + 1U);
        storePut32(StoreCandidate + PRM_STORE_CRC_OFFSET, storeImageCrc(StoreCandidate));
    }
    return PRM_ACCESS_OK;
}

static PRM_ACCESS_STATUS storeRequest(const PRM_ACCESS *Access, const void *Value,
    UINT16 Length, BOOL WriteRam, PRM_STORE_CHECK Check)
{
    PRM_ACCESS Native;
    PRM_ACCESS_STATUS Result;
    PRM_STORE_ERROR Error = PRM_STORE_ERROR_NONE;
    const PRM_ATTR_T *Attribute;
    OBJCONST TSDOINFOENTRYDESC OBJMEM *Description;
    if (PrmStoreIsBusy())
    {
        return PRM_ACCESS_STATE;
    }
    if (!StoreReady)
    {
        return PRM_ACCESS_UNSUPPORTED;
    }
    if (Access == NULL || Access->Attribute == NULL || Access->Context == NULL ||
        Value == NULL || Check == NULL)
    {
        return storeReject(PRM_ACCESS_ARGUMENT, PRM_STORE_ERROR_INTERNAL);
    }
    Attribute = Access->Attribute;
    if (PrmAccessGetByNo(Attribute->ParamNo) != Attribute)
    {
        return storeReject(PRM_ACCESS_NOT_FOUND, PRM_STORE_ERROR_PARAMETER);
    }
    if (Length == 0U || Length != Attribute->DataLength || Length > sizeof(StoreRequestValue))
    {
        return storeReject(PRM_ACCESS_LENGTH, PRM_STORE_ERROR_LENGTH);
    }
    Result = Check(Attribute, Value, &Error);
    if (Result != PRM_ACCESS_OK)
    {
        return storeReject(Result, Error);
    }
    if (Attribute->eepromIndex >= StoreCount ||
        StoreEntries[Attribute->eepromIndex].Attribute != Attribute)
    {
        return storeReject(PRM_ACCESS_UNSUPPORTED, PRM_STORE_ERROR_NOT_SAVEABLE);
    }
    Result = storeAccess(Attribute, &Native);
    if (Result != PRM_ACCESS_OK ||
        (Access->ExpectedRam != NULL && Native.ExpectedRam != Access->ExpectedRam))
    {
        return storeReject(Result == PRM_ACCESS_OK ? PRM_ACCESS_ARGUMENT : Result,
                           PRM_STORE_ERROR_INTERNAL);
    }
    Description = OBJ_GetEntryDesc(OBJ_GetObjectHandle(Attribute->Index), Attribute->SubIndex);
    if ((Description->ObjAccess & ACCESS_READ) == 0U || (Description->ObjAccess & ACCESS_WRITE) == 0U)
    {
        return storeReject(PRM_ACCESS_READ_ONLY, PRM_STORE_ERROR_NOT_SAVEABLE);
    }
    Native.Context = Access->Context;
    StoreRequestAccess = Native;
    memcpy(StoreRequestValue.Bytes, Value, Length);
    StoreRequestCheck = Check;
    StoreWriteRam = WriteRam;
    StoreRamChanged = FALSE;
    StoreSkipCommit = FALSE;
    StoreResult = PRM_ACCESS_STATE;
    storeSetStatus(PRM_STORE_CHECKING, PRM_STORE_ERROR_NONE);
    return PRM_ACCESS_OK;
}

PRM_ACCESS_STATUS PrmStoreWriteControl(UINT32 Control,
    const PRM_ACCESS_CONTEXT *Context, PRM_STORE_CHECK Check)
{
    UINT16 Command = (UINT16)Control;
    UINT32 Previous = ParameterStoreCommand0x500A;
    const PRM_ATTR_T *Attribute;
    PRM_ACCESS Access;
    PRM_ACCESS_VALUE Value;
    PRM_ACCESS_STATUS Result;
    if (PrmStoreIsBusy())
    {
        return PRM_ACCESS_STATE;
    }
    if ((Command & 0xFFFCU) != 0U || Command == 3U ||
        ((Command & PRM_STORE_CONTROL_ACK) != 0U && (Control >> PRM_STORE_TARGET_SHIFT) != 0U))
    {
        return storeReject(PRM_ACCESS_RANGE, PRM_STORE_ERROR_CONTROL);
    }
    if ((Command & PRM_STORE_CONTROL_ACK) != 0U)
    {
        if (!StoreReady)
        {
            return PRM_ACCESS_UNSUPPORTED; /* 确认不等于重新初始化，不能抹掉存储故障。 */
        }
        ParameterStoreCommand0x500A = Control;
        StoreResult = PRM_ACCESS_OK;
        storeSetStatus(PRM_STORE_READY, PRM_STORE_ERROR_NONE);
        return PRM_ACCESS_OK;
    }
    if ((Command & PRM_STORE_CONTROL_SAVE) == 0U)
    {
        ParameterStoreCommand0x500A = Control; /* 只拉低触发位，不清除已锁存结果。 */
        return PRM_ACCESS_OK;
    }
    if (!StoreReady)
    {
        return PRM_ACCESS_UNSUPPORTED;
    }
    if ((Previous & PRM_STORE_CONTROL_SAVE) != 0U)
    {
        ParameterStoreCommand0x500A = Control;
        return PRM_ACCESS_OK; /* 保持高电平不会重复保存。 */
    }
    /* 消费本次上升沿；即便拒绝，也须先拉低才能再次触发。 */
    ParameterStoreCommand0x500A = Control;
    Attribute = PrmAccessGetByNo((UINT16)(Control >> PRM_STORE_TARGET_SHIFT));
    if (Attribute == NULL)
    {
        return storeReject(PRM_ACCESS_NOT_FOUND, PRM_STORE_ERROR_PARAMETER);
    }
    Result = storeAccess(Attribute, &Access);
    if (Result != PRM_ACCESS_OK || Attribute->DataLength > sizeof(Value))
    {
        return storeReject(Result == PRM_ACCESS_OK ? PRM_ACCESS_LENGTH : Result,
                           PRM_STORE_ERROR_INTERNAL);
    }
    Access.Context = Context;
    Result = PrmAccessRead(&Access, Value.Bytes, Attribute->DataLength);
    if (Result != PRM_ACCESS_OK)
    {
        return storeReject(Result, PRM_STORE_ERROR_INTERNAL);
    }
    return storeRequest(&Access, Value.Bytes, Attribute->DataLength, FALSE, Check);
}

void PrmStoreTask(void)
{
    PRM_ACCESS_STATUS Result;
    PRM_STORE_ERROR Error = PRM_STORE_ERROR_NONE;
    if (!PrmStoreIsBusy())
    {
        return;
    }
    if (StoreState == PRM_STORE_CHECKING || StoreState == PRM_STORE_WRITING)
    {
        Result = StoreRequestCheck(StoreRequestAccess.Attribute, StoreRequestValue.Bytes, &Error);
        if (Result != PRM_ACCESS_OK)
        {
            storeFinishFailure(Result, Error, FALSE);
            return;
        }
    }
    if (StoreState == PRM_STORE_CHECKING)
    {
        Result = storePrepare();
        if (Result != PRM_ACCESS_OK)
        {
            storeFinishFailure(Result, StoreValidationError, FALSE);
            return;
        }
        if (StoreWriteRam)
        {
            Result = PrmAccessRead(&StoreRequestAccess, StoreOldValue.Bytes,
                                  StoreRequestAccess.Attribute->DataLength);
            if (Result == PRM_ACCESS_OK)
            {
                Result = PrmAccessWrite(&StoreRequestAccess, StoreRequestValue.Bytes,
                                       StoreRequestAccess.Attribute->DataLength);
            }
            if (Result != PRM_ACCESS_OK)
            {
                storeFinishFailure(Result, PRM_STORE_ERROR_INTERNAL, Result == PRM_ACCESS_ROLLBACK);
                return;
            }
            StoreRamChanged = TRUE;
        }
        storeSetStatus(PRM_STORE_WRITING, PRM_STORE_ERROR_NONE);
        return;
    }
    if (StoreState == PRM_STORE_WRITING)
    {
        if (StoreSkipCommit)
        {
            StoreRamChanged = FALSE;
            StoreResult = PRM_ACCESS_OK;
            storeSetStatus(PRM_STORE_DONE, PRM_STORE_ERROR_NONE);
            return;
        }
        StoreTarget = StoreActiveSlot == 0U ? 1U : 0U;
        if (!storeRead(StoreTarget, StorePreviousSlot))
        {
            storeFinishFailure(PRM_ACCESS_SAVE_FAILED, PRM_STORE_ERROR_WRITE, TRUE);
            return;
        }
        if (!storeWrite(StoreTarget, StoreCandidate) || !StoreBackend.Commit(StoreBackend.Context))
        {
            (void)storeWrite(StoreTarget, StorePreviousSlot);
            storeFinishFailure(PRM_ACCESS_SAVE_FAILED, PRM_STORE_ERROR_WRITE, TRUE);
            return;
        }
        storeSetStatus(PRM_STORE_VERIFYING, PRM_STORE_ERROR_NONE);
        return;
    }
    /* 独立核对阶段读取驱动缓存，不把缓存核对冒充为物理 Flash 读回。 */
    if (!storeRead(StoreTarget, StoreVerify) ||
        memcmp(StoreVerify, StoreCandidate, sizeof(StoreCandidate)) != 0 ||
        storeImageKind(StoreVerify) != 1U)
    {
        (void)storeWrite(StoreTarget, StorePreviousSlot);
        storeFinishFailure(PRM_ACCESS_SAVE_FAILED, PRM_STORE_ERROR_VERIFY, TRUE);
        return;
    }
    memcpy(StoreImage, StoreCandidate, sizeof(StoreImage));
    StoreActiveSlot = StoreTarget;
    StoreRecovered = FALSE;
    StoreRamChanged = FALSE;
    StoreResult = PRM_ACCESS_OK;
    storeSetStatus(PRM_STORE_DONE, PRM_STORE_ERROR_NONE);
}

PRM_ACCESS_STATUS PrmStoreWriteAndSave(const PRM_ACCESS *Access, const void *Value,
                                     UINT16 Length, PRM_STORE_CHECK Check)
{
    PRM_ACCESS_STATUS Result = storeRequest(Access, Value, Length, TRUE, Check);
    if (Result != PRM_ACCESS_OK)
    {
        return Result;
    }
    /* 共用同一任务；仅原有 Operation=1 调用在本次请求内推进到最终结果。 */
    while (PrmStoreIsBusy())
    {
        PrmStoreTask();
    }
    return StoreResult;
}
