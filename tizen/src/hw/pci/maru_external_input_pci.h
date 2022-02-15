/*
 * Common implementation of MARU Virtual External Input device by PCI bus.
 *
 * Copyright (c) 2011 - 2013 Samsung Electronics Co., Ltd All Rights Reserved
 *
 * Contact:
 * GunSoo Kim <gunsoo83.kim@samsung.com>
 * HyunJin Lee <hyunjin816.lee@samsung.com>
 * SangHo Park <sangho1206.park@samsung.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA  02110-1301, USA.
 *
 * Contributors:
 * - S-Core Co., Ltd
 *
 */
#ifndef _MARU_EXTERNAL_INPUT_PCI_H_
#define _MARU_EXTERNAL_INPUT_PCI_H_

#include "hw/pci/pci.h"
#include "qemu/thread.h"

#define CLEAR(x) memset(&(x), 0, sizeof(x))

#define MARU_PCI_EXTERNAL_INPUT_DEVICE_NAME     "maru-external-input-pci"

#define MARU_EXTINPUT_MEM_SIZE    (4 * 1024 * 1024)   /* 4MB */
#define MARU_EXTINPUT_REG_SIZE    (256)               /* 64 * 4Byte */

#define MARU_EXTINPUT_MAX_PARAM    20
#define MARU_EXTINPUT_SKIPFRAMES    2

#define MARU_EXTINPUT_CMD_INIT           0x00
#define MARU_EXTINPUT_CMD_ISR            0x04
#define MARU_EXTINPUT_CMD_ISR_STATE      0x08
#define MARU_EXTINPUT_CMD_S_DATA         0x0C
#define MARU_EXTINPUT_CMD_G_DATA         0x10
#define MARU_EXTINPUT_CMD_DATACLR        0x14
#define MARU_EXTINPUT_ONOFF_STATE        0x18

#define MARU_HDMI_CMD_OPEN               0x1C
#define MARU_HDMI_CMD_CLOSE              0x20
#define MARU_HDMI_CMD_START_PREVIEW      0x24
#define MARU_HDMI_CMD_STOP_PREVIEW       0x28
#define MARU_HDMI_CMD_S_FMT              0x2C
#define MARU_HDMI_CMD_G_FMT              0x30
#define MARU_HDMI_CMD_S_CTRL             0x34
#define MARU_HDMI_CMD_S_EXT_CTRLS        0x38
#define MARU_HDMI_CMD_G_EXT_CTRLS        0x3C
#define MARU_COMPOSITE_CMD_OPEN          0x40
#define MARU_COMPOSITE_CMD_CLOSE         0x44
#define MARU_COMPOSITE_CMD_START_PREVIEW 0x48
#define MARU_COMPOSITE_CMD_STOP_PREVIEW  0x4C
#define MARU_COMPOSITE_CMD_S_INPUT       0x50
#define MARU_COMPOSITE_CMD_S_CTRL        0x54
#define MARU_COMPOSITE_CMD_G_EXT_CTRLS   0x58

#define MARU_COMPONENT_CMD_OPEN          0x5C
#define MARU_COMPONENT_CMD_CLOSE         0x60
#define MARU_COMPONENT_CMD_START_PREVIEW 0x64
#define MARU_COMPONENT_CMD_STOP_PREVIEW  0x68
#define MARU_COMPONENT_CMD_S_CTRL        0x6C
#define MARU_COMPONENT_CMD_S_EXT_CTRLS   0x70
#define MARU_COMPONENT_CMD_G_EXT_CTRLS   0x74

#define MARU_SWITCH_CMD_S_INPUT          0x78
#define MARU_ATV_LOCK_STATUS             0x7C

#define MARU_EXTINPUT_PLATFORM_TYPE      0x80

#define FULLHD_WIDTH  1920
#define FULLHD_HEIGHT 1080

#define ATV_WIDTH  720
#define ATV_HEIGHT 480

typedef struct MaruExtInputState MaruExtInputState;
typedef struct MaruExtInputParam MaruExtInputParam;

struct MaruExtInputParam {
    uint32_t    top;
    uint32_t    retVal;
    uint32_t    errCode;
    uint32_t    stack[MARU_EXTINPUT_MAX_PARAM];
};

struct MaruExtInputState {
    PCIDevice           dev;
    MaruExtInputParam   *param;
    QemuThread          thread_id;
    QemuMutex           thread_mutex;;
    QEMUBH              *tx_bh;

    char                *stillimg;
    char                *wsi;
    bool                destroying;
    int                 platform_type; /* for platform compatibility */
    void                *vaddr;     /* vram ptr */
    uint32_t            isr;
    uint32_t            isr_state;
    uint32_t            streamon;
    uint32_t            req_frame;

    MemoryRegion        vram;
    MemoryRegion        mmio;
};

struct ext_resolution {
    uint32_t width;
    uint32_t height;
    const char* filename;
};

enum {
    _MC_THREAD_PAUSED,
    _MC_THREAD_STREAMON,
    _MC_THREAD_STREAMOFF,
};

enum {
    _ISR_FILLBUF = 1,
    _ISR_EXTINPUT,
};

enum input_type {
    AV,
    ATV,
    COMPONENT,
    SCART,
    HDMI,
    MAX_TYPE
};

int maru_external_input_pci_init(PCIBus *bus);
void send_to_extinput(uint32_t change_state, uint32_t bitmap);

/*
   These defines, enum, structurs are V4L2 specific in linux/videodev2.h
   Add these data for compatible with Windows/Mac
 */
#define VIDEO_MAX_FRAME               32
#define VIDEO_MAX_PLANES               8

/*  Four-character-code (FOURCC) */
#define v4l2_fourcc(a, b, c, d)\
    ((uint32_t)(a) | ((uint32_t)(b) << 8) | ((uint32_t)(c) << 16) | ((uint32_t)(d) << 24))

/*      Pixel format         FOURCC                          depth  Description  */

/* RGB formats */
#define V4L2_PIX_FMT_RGB332  v4l2_fourcc('R', 'G', 'B', '1') /*  8  RGB-3-3-2     */
#define V4L2_PIX_FMT_RGB444  v4l2_fourcc('R', '4', '4', '4') /* 16  xxxxrrrr ggggbbbb */
#define V4L2_PIX_FMT_RGB555  v4l2_fourcc('R', 'G', 'B', 'O') /* 16  RGB-5-5-5     */
#define V4L2_PIX_FMT_RGB565  v4l2_fourcc('R', 'G', 'B', 'P') /* 16  RGB-5-6-5     */
#define V4L2_PIX_FMT_RGB555X v4l2_fourcc('R', 'G', 'B', 'Q') /* 16  RGB-5-5-5 BE  */
#define V4L2_PIX_FMT_RGB565X v4l2_fourcc('R', 'G', 'B', 'R') /* 16  RGB-5-6-5 BE  */
#define V4L2_PIX_FMT_BGR666  v4l2_fourcc('B', 'G', 'R', 'H') /* 18  BGR-6-6-6     */
#define V4L2_PIX_FMT_BGR24   v4l2_fourcc('B', 'G', 'R', '3') /* 24  BGR-8-8-8     */
#define V4L2_PIX_FMT_RGB24   v4l2_fourcc('R', 'G', 'B', '3') /* 24  RGB-8-8-8     */
#define V4L2_PIX_FMT_BGR32   v4l2_fourcc('B', 'G', 'R', '4') /* 32  BGR-8-8-8-8   */
#define V4L2_PIX_FMT_RGB32   v4l2_fourcc('R', 'G', 'B', '4') /* 32  RGB-8-8-8-8   */

/* Grey formats */
#define V4L2_PIX_FMT_GREY    v4l2_fourcc('G', 'R', 'E', 'Y') /*  8  Greyscale     */
#define V4L2_PIX_FMT_Y4      v4l2_fourcc('Y', '0', '4', ' ') /*  4  Greyscale     */
#define V4L2_PIX_FMT_Y6      v4l2_fourcc('Y', '0', '6', ' ') /*  6  Greyscale     */
#define V4L2_PIX_FMT_Y10     v4l2_fourcc('Y', '1', '0', ' ') /* 10  Greyscale     */
#define V4L2_PIX_FMT_Y12     v4l2_fourcc('Y', '1', '2', ' ') /* 12  Greyscale     */
#define V4L2_PIX_FMT_Y16     v4l2_fourcc('Y', '1', '6', ' ') /* 16  Greyscale     */

/* Grey bit-packed formats */
#define V4L2_PIX_FMT_Y10BPACK    v4l2_fourcc('Y', '1', '0', 'B') /* 10  Greyscale bit-packed */

/* Palette formats */
#define V4L2_PIX_FMT_PAL8    v4l2_fourcc('P', 'A', 'L', '8') /*  8  8-bit palette */

/* Luminance+Chrominance formats */
#define V4L2_PIX_FMT_YVU410  v4l2_fourcc('Y', 'V', 'U', '9') /*  9  YVU 4:1:0     */
#define V4L2_PIX_FMT_YVU420  v4l2_fourcc('Y', 'V', '1', '2') /* 12  YVU 4:2:0     */
#define V4L2_PIX_FMT_YUYV    v4l2_fourcc('Y', 'U', 'Y', 'V') /* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_YYUV    v4l2_fourcc('Y', 'Y', 'U', 'V') /* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_YVYU    v4l2_fourcc('Y', 'V', 'Y', 'U') /* 16 YVU 4:2:2 */
#define V4L2_PIX_FMT_UYVY    v4l2_fourcc('U', 'Y', 'V', 'Y') /* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_VYUY    v4l2_fourcc('V', 'Y', 'U', 'Y') /* 16  YUV 4:2:2     */
#define V4L2_PIX_FMT_YUV422P v4l2_fourcc('4', '2', '2', 'P') /* 16  YVU422 planar */
#define V4L2_PIX_FMT_YUV411P v4l2_fourcc('4', '1', '1', 'P') /* 16  YVU411 planar */
#define V4L2_PIX_FMT_Y41P    v4l2_fourcc('Y', '4', '1', 'P') /* 12  YUV 4:1:1     */
#define V4L2_PIX_FMT_YUV444  v4l2_fourcc('Y', '4', '4', '4') /* 16  xxxxyyyy uuuuvvvv */
#define V4L2_PIX_FMT_YUV555  v4l2_fourcc('Y', 'U', 'V', 'O') /* 16  YUV-5-5-5     */
#define V4L2_PIX_FMT_YUV565  v4l2_fourcc('Y', 'U', 'V', 'P') /* 16  YUV-5-6-5     */
#define V4L2_PIX_FMT_YUV32   v4l2_fourcc('Y', 'U', 'V', '4') /* 32  YUV-8-8-8-8   */
#define V4L2_PIX_FMT_YUV410  v4l2_fourcc('Y', 'U', 'V', '9') /*  9  YUV 4:1:0     */
#define V4L2_PIX_FMT_YUV420  v4l2_fourcc('Y', 'U', '1', '2') /* 12  YUV 4:2:0     */
#define V4L2_PIX_FMT_HI240   v4l2_fourcc('H', 'I', '2', '4') /*  8  8-bit color   */
#define V4L2_PIX_FMT_HM12    v4l2_fourcc('H', 'M', '1', '2') /*  8  YUV 4:2:0 16x16 macroblocks */
#define V4L2_PIX_FMT_M420    v4l2_fourcc('M', '4', '2', '0') /* 12  YUV 4:2:0 2 lines y, 1 line uv interleaved */

/* two planes -- one Y, one Cr + Cb interleaved  */
#define V4L2_PIX_FMT_NV12    v4l2_fourcc('N', 'V', '1', '2') /* 12  Y/CbCr 4:2:0  */
#define V4L2_PIX_FMT_NV21    v4l2_fourcc('N', 'V', '2', '1') /* 12  Y/CrCb 4:2:0  */
#define V4L2_PIX_FMT_NV16    v4l2_fourcc('N', 'V', '1', '6') /* 16  Y/CbCr 4:2:2  */
#define V4L2_PIX_FMT_NV61    v4l2_fourcc('N', 'V', '6', '1') /* 16  Y/CrCb 4:2:2  */

/* two non contiguous planes - one Y, one Cr + Cb interleaved  */
#define V4L2_PIX_FMT_NV12M   v4l2_fourcc('N', 'M', '1', '2') /* 12  Y/CbCr 4:2:0  */
#define V4L2_PIX_FMT_NV12MT  v4l2_fourcc('T', 'M', '1', '2') /* 12  Y/CbCr 4:2:0 64x32 macroblocks */

/* three non contiguous planes - Y, Cb, Cr */
#define V4L2_PIX_FMT_YUV420M v4l2_fourcc('Y', 'M', '1', '2') /* 12  YUV420 planar */

/* Bayer formats - see http://www.siliconimaging.com/RGB%20Bayer.htm */
#define V4L2_PIX_FMT_SBGGR8  v4l2_fourcc('B', 'A', '8', '1') /*  8  BGBG.. GRGR.. */
#define V4L2_PIX_FMT_SGBRG8  v4l2_fourcc('G', 'B', 'R', 'G') /*  8  GBGB.. RGRG.. */
#define V4L2_PIX_FMT_SGRBG8  v4l2_fourcc('G', 'R', 'B', 'G') /*  8  GRGR.. BGBG.. */
#define V4L2_PIX_FMT_SRGGB8  v4l2_fourcc('R', 'G', 'G', 'B') /*  8  RGRG.. GBGB.. */
#define V4L2_PIX_FMT_SBGGR10 v4l2_fourcc('B', 'G', '1', '0') /* 10  BGBG.. GRGR.. */
#define V4L2_PIX_FMT_SGBRG10 v4l2_fourcc('G', 'B', '1', '0') /* 10  GBGB.. RGRG.. */
#define V4L2_PIX_FMT_SGRBG10 v4l2_fourcc('B', 'A', '1', '0') /* 10  GRGR.. BGBG.. */
#define V4L2_PIX_FMT_SRGGB10 v4l2_fourcc('R', 'G', '1', '0') /* 10  RGRG.. GBGB.. */
#define V4L2_PIX_FMT_SBGGR12 v4l2_fourcc('B', 'G', '1', '2') /* 12  BGBG.. GRGR.. */
#define V4L2_PIX_FMT_SGBRG12 v4l2_fourcc('G', 'B', '1', '2') /* 12  GBGB.. RGRG.. */
#define V4L2_PIX_FMT_SGRBG12 v4l2_fourcc('B', 'A', '1', '2') /* 12  GRGR.. BGBG.. */
#define V4L2_PIX_FMT_SRGGB12 v4l2_fourcc('R', 'G', '1', '2') /* 12  RGRG.. GBGB.. */
    /* 10bit raw bayer DPCM compressed to 8 bits */
#define V4L2_PIX_FMT_SGRBG10DPCM8 v4l2_fourcc('B', 'D', '1', '0')
    /*
     * 10bit raw bayer, expanded to 16 bits
     * xxxxrrrrrrrrrrxxxxgggggggggg xxxxggggggggggxxxxbbbbbbbbbb...
     */
#define V4L2_PIX_FMT_SBGGR16 v4l2_fourcc('B', 'Y', 'R', '2') /* 16  BGBG.. GRGR.. */

/* compressed formats */
#define V4L2_PIX_FMT_MJPEG    v4l2_fourcc('M', 'J', 'P', 'G') /* Motion-JPEG   */
#define V4L2_PIX_FMT_JPEG     v4l2_fourcc('J', 'P', 'E', 'G') /* JFIF JPEG     */
#define V4L2_PIX_FMT_DV       v4l2_fourcc('d', 'v', 's', 'd') /* 1394          */
#define V4L2_PIX_FMT_MPEG     v4l2_fourcc('M', 'P', 'E', 'G') /* MPEG-1/2/4 Multiplexed */
#define V4L2_PIX_FMT_H264     v4l2_fourcc('H', '2', '6', '4') /* H264 with start codes */
#define V4L2_PIX_FMT_H264_NO_SC v4l2_fourcc('A', 'V', 'C', '1') /* H264 without start codes */
#define V4L2_PIX_FMT_H263     v4l2_fourcc('H', '2', '6', '3') /* H263          */
#define V4L2_PIX_FMT_MPEG1    v4l2_fourcc('M', 'P', 'G', '1') /* MPEG-1 ES     */
#define V4L2_PIX_FMT_MPEG2    v4l2_fourcc('M', 'P', 'G', '2') /* MPEG-2 ES     */
#define V4L2_PIX_FMT_MPEG4    v4l2_fourcc('M', 'P', 'G', '4') /* MPEG-4 ES     */
#define V4L2_PIX_FMT_XVID     v4l2_fourcc('X', 'V', 'I', 'D') /* Xvid           */
#define V4L2_PIX_FMT_VC1_ANNEX_G v4l2_fourcc('V', 'C', '1', 'G') /* SMPTE 421M Annex G compliant stream */
#define V4L2_PIX_FMT_VC1_ANNEX_L v4l2_fourcc('V', 'C', '1', 'L') /* SMPTE 421M Annex L compliant stream */

/*  Vendor-specific formats   */
#define V4L2_PIX_FMT_CPIA1    v4l2_fourcc('C', 'P', 'I', 'A') /* cpia1 YUV */
#define V4L2_PIX_FMT_WNVA     v4l2_fourcc('W', 'N', 'V', 'A') /* Winnov hw compress */
#define V4L2_PIX_FMT_SN9C10X  v4l2_fourcc('S', '9', '1', '0') /* SN9C10x compression */
#define V4L2_PIX_FMT_SN9C20X_I420 v4l2_fourcc('S', '9', '2', '0') /* SN9C20x YUV 4:2:0 */
#define V4L2_PIX_FMT_PWC1     v4l2_fourcc('P', 'W', 'C', '1') /* pwc older webcam */
#define V4L2_PIX_FMT_PWC2     v4l2_fourcc('P', 'W', 'C', '2') /* pwc newer webcam */
#define V4L2_PIX_FMT_ET61X251 v4l2_fourcc('E', '6', '2', '5') /* ET61X251 compression */
#define V4L2_PIX_FMT_SPCA501  v4l2_fourcc('S', '5', '0', '1') /* YUYV per line */
#define V4L2_PIX_FMT_SPCA505  v4l2_fourcc('S', '5', '0', '5') /* YYUV per line */
#define V4L2_PIX_FMT_SPCA508  v4l2_fourcc('S', '5', '0', '8') /* YUVY per line */
#define V4L2_PIX_FMT_SPCA561  v4l2_fourcc('S', '5', '6', '1') /* compressed GBRG bayer */
#define V4L2_PIX_FMT_PAC207   v4l2_fourcc('P', '2', '0', '7') /* compressed BGGR bayer */
#define V4L2_PIX_FMT_MR97310A v4l2_fourcc('M', '3', '1', '0') /* compressed BGGR bayer */
#define V4L2_PIX_FMT_SN9C2028 v4l2_fourcc('S', 'O', 'N', 'X') /* compressed GBRG bayer */
#define V4L2_PIX_FMT_SQ905C   v4l2_fourcc('9', '0', '5', 'C') /* compressed RGGB bayer */
#define V4L2_PIX_FMT_PJPG     v4l2_fourcc('P', 'J', 'P', 'G') /* Pixart 73xx JPEG */
#define V4L2_PIX_FMT_OV511    v4l2_fourcc('O', '5', '1', '1') /* ov511 JPEG */
#define V4L2_PIX_FMT_OV518    v4l2_fourcc('O', '5', '1', '8') /* ov518 JPEG */
#define V4L2_PIX_FMT_STV0680  v4l2_fourcc('S', '6', '8', '0') /* stv0680 bayer */
#define V4L2_PIX_FMT_TM6000   v4l2_fourcc('T', 'M', '6', '0') /* tm5600/tm60x0 */
#define V4L2_PIX_FMT_CIT_YYVYUY v4l2_fourcc('C', 'I', 'T', 'V') /* one line of Y then 1 line of VYUY */
#define V4L2_PIX_FMT_KONICA420  v4l2_fourcc('K', 'O', 'N', 'I') /* YUV420 planar in blocks of 256 pixels */
#define V4L2_PIX_FMT_JPGL   v4l2_fourcc('J', 'P', 'G', 'L') /* JPEG-Lite */
#define V4L2_PIX_FMT_SE401      v4l2_fourcc('S', '4', '0', '1') /* se401 janggu compressed rgb */

/*  Values for ctrl_class field */
#define V4L2_CTRL_CLASS_USER 0x00980000 /* Old-style 'user' controls */
#define V4L2_CTRL_CLASS_MPEG 0x00990000 /* MPEG-compression controls */
#define V4L2_CTRL_CLASS_CAMERA 0x009a0000   /* Camera class controls */
#define V4L2_CTRL_CLASS_FM_TX 0x009b0000    /* FM Modulator control class */
#define V4L2_CTRL_CLASS_FLASH 0x009c0000    /* Camera flash controls */

#define V4L2_CTRL_ID_MASK         (0x0fffffff)
#define V4L2_CTRL_ID2CLASS(id)    ((id) & 0x0fff0000UL)
#define V4L2_CTRL_DRIVER_PRIV(id) (((id) & 0xffff) >= 0x1000)

/*  Control flags  */
#define V4L2_CTRL_FLAG_DISABLED     0x0001
#define V4L2_CTRL_FLAG_GRABBED      0x0002
#define V4L2_CTRL_FLAG_READ_ONLY    0x0004
#define V4L2_CTRL_FLAG_UPDATE       0x0008
#define V4L2_CTRL_FLAG_INACTIVE     0x0010
#define V4L2_CTRL_FLAG_SLIDER       0x0020
#define V4L2_CTRL_FLAG_WRITE_ONLY   0x0040
#define V4L2_CTRL_FLAG_VOLATILE     0x0080

/*  Query flag, to be ORed with the control ID */
#define V4L2_CTRL_FLAG_NEXT_CTRL    0x80000000

/*  User-class control IDs defined by V4L2 */
#define V4L2_CID_MAX_CTRLS      1024
#define V4L2_CID_BASE           (V4L2_CTRL_CLASS_USER | 0x900)
#define V4L2_CID_USER_BASE      V4L2_CID_BASE
/*  IDs reserved for driver specific controls */
#define V4L2_CID_PRIVATE_BASE       0x08000000

#define V4L2_CID_USER_CLASS         (V4L2_CTRL_CLASS_USER | 1)
#define V4L2_CID_BRIGHTNESS     (V4L2_CID_BASE+0)
#define V4L2_CID_CONTRAST       (V4L2_CID_BASE+1)
#define V4L2_CID_SATURATION     (V4L2_CID_BASE+2)
#define V4L2_CID_HUE            (V4L2_CID_BASE+3)
#define V4L2_CID_AUDIO_VOLUME       (V4L2_CID_BASE+5)
#define V4L2_CID_AUDIO_BALANCE      (V4L2_CID_BASE+6)
#define V4L2_CID_AUDIO_BASS     (V4L2_CID_BASE+7)
#define V4L2_CID_AUDIO_TREBLE       (V4L2_CID_BASE+8)
#define V4L2_CID_AUDIO_MUTE     (V4L2_CID_BASE+9)
#define V4L2_CID_AUDIO_LOUDNESS     (V4L2_CID_BASE+10)
#define V4L2_CID_BLACK_LEVEL        (V4L2_CID_BASE+11) /* Deprecated */
#define V4L2_CID_AUTO_WHITE_BALANCE (V4L2_CID_BASE+12)
#define V4L2_CID_DO_WHITE_BALANCE   (V4L2_CID_BASE+13)
#define V4L2_CID_RED_BALANCE        (V4L2_CID_BASE+14)
#define V4L2_CID_BLUE_BALANCE       (V4L2_CID_BASE+15)
#define V4L2_CID_GAMMA          (V4L2_CID_BASE+16)
#define V4L2_CID_WHITENESS      (V4L2_CID_GAMMA) /* Deprecated */
#define V4L2_CID_EXPOSURE       (V4L2_CID_BASE+17)
#define V4L2_CID_AUTOGAIN       (V4L2_CID_BASE+18)
#define V4L2_CID_GAIN           (V4L2_CID_BASE+19)
#define V4L2_CID_HFLIP          (V4L2_CID_BASE+20)
#define V4L2_CID_VFLIP          (V4L2_CID_BASE+21)
/* Deprecated; use V4L2_CID_PAN_RESET and V4L2_CID_TILT_RESET */
#define V4L2_CID_HCENTER        (V4L2_CID_BASE+22)
#define V4L2_CID_VCENTER        (V4L2_CID_BASE+23)
#define V4L2_CID_POWER_LINE_FREQUENCY   (V4L2_CID_BASE+24)
#define V4L2_CID_HUE_AUTO           (V4L2_CID_BASE+25)
#define V4L2_CID_WHITE_BALANCE_TEMPERATURE  (V4L2_CID_BASE+26)
#define V4L2_CID_SHARPNESS          (V4L2_CID_BASE+27)
#define V4L2_CID_BACKLIGHT_COMPENSATION     (V4L2_CID_BASE+28)
#define V4L2_CID_CHROMA_AGC                     (V4L2_CID_BASE+29)
#define V4L2_CID_COLOR_KILLER                   (V4L2_CID_BASE+30)
#define V4L2_CID_COLORFX            (V4L2_CID_BASE+31)

#define V4L2_CTRL_CLASS_DV 0x00a00000 /* Digital Video controls */
#define V4L2_CID_DV_CLASS_BASE (V4L2_CTRL_CLASS_DV | 0x900)
#define V4L2_CID_DV_VIDEO_OUTPUT (V4L2_CID_DV_CLASS_BASE + 200)

/*
 *  E N U M S
 */
enum v4l2_field {
    V4L2_FIELD_ANY           = 0, /* driver can choose from none,
                     top, bottom, interlaced
                     depending on whatever it thinks
                     is approximate ... */
    V4L2_FIELD_NONE          = 1, /* this device has no fields ... */
    V4L2_FIELD_TOP           = 2, /* top field only */
    V4L2_FIELD_BOTTOM        = 3, /* bottom field only */
    V4L2_FIELD_INTERLACED    = 4, /* both fields interlaced */
    V4L2_FIELD_SEQ_TB        = 5, /* both fields sequential into one
                     buffer, top-bottom order */
    V4L2_FIELD_SEQ_BT        = 6, /* same as above + bottom-top order */
    V4L2_FIELD_ALTERNATE     = 7, /* both fields alternating into
                     separate buffers */
    V4L2_FIELD_INTERLACED_TB = 8, /* both fields interlaced, top field
                     first and the top field is
                     transmitted first */
    V4L2_FIELD_INTERLACED_BT = 9, /* both fields interlaced, top field
                     first and the bottom field is
                     transmitted first */
};

/* see also http://vektor.theorem.ca/graphics/ycbcr/ */
enum v4l2_colorspace {
    /* ITU-R 601 -- broadcast NTSC/PAL */
    V4L2_COLORSPACE_SMPTE170M     = 1,

    /* 1125-Line (US) HDTV */
    V4L2_COLORSPACE_SMPTE240M     = 2,

    /* HD and modern captures. */
    V4L2_COLORSPACE_REC709        = 3,

    /* broken BT878 extents (601, luma range 16-253 instead of 16-235) */
    V4L2_COLORSPACE_BT878         = 4,

    /* These should be useful.  Assume 601 extents. */
    V4L2_COLORSPACE_470_SYSTEM_M  = 5,
    V4L2_COLORSPACE_470_SYSTEM_BG = 6,

    /* I know there will be cameras that send this.  So, this is
     * unspecified chromaticities and full 0-255 on each of the
     * Y'CbCr components
     */
    V4L2_COLORSPACE_JPEG          = 7,

    /* For RGB colourspaces, this is probably a good start. */
    V4L2_COLORSPACE_SRGB          = 8,
};

enum v4l2_buf_type {
    V4L2_BUF_TYPE_VIDEO_CAPTURE        = 1,
    V4L2_BUF_TYPE_VIDEO_OUTPUT         = 2,
    V4L2_BUF_TYPE_VIDEO_OVERLAY        = 3,
    V4L2_BUF_TYPE_VBI_CAPTURE          = 4,
    V4L2_BUF_TYPE_VBI_OUTPUT           = 5,
    V4L2_BUF_TYPE_SLICED_VBI_CAPTURE   = 6,
    V4L2_BUF_TYPE_SLICED_VBI_OUTPUT    = 7,
#if 1
    /* Experimental */
    V4L2_BUF_TYPE_VIDEO_OUTPUT_OVERLAY = 8,
#endif
    V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE = 9,
    V4L2_BUF_TYPE_VIDEO_OUTPUT_MPLANE  = 10,
    V4L2_BUF_TYPE_PRIVATE              = 0x80,
};

struct v4l2_control {
    uint32_t             id;
    int32_t              value;
};

/*
 *  V I D E O   I M A G E   F O R M A T
 */
struct v4l2_pix_format {
    uint32_t                width;
    uint32_t            height;
    uint32_t            pixelformat;
    enum v4l2_field     field;
    uint32_t                bytesperline;   /* for padding, zero if unused */
    uint32_t                sizeimage;
    enum v4l2_colorspace    colorspace;
    uint32_t            priv;       /* private data, depends on pixelformat */
};

struct v4l2_rect {
    int32_t   left;
    int32_t   top;
    int32_t   width;
    int32_t   height;
};

struct v4l2_clip {
    struct v4l2_rect        c;
    struct v4l2_clip    *next;
};

struct v4l2_window {
    struct v4l2_rect        w;
    enum v4l2_field     field;
    uint32_t            chromakey;
    struct v4l2_clip    *clips;
    uint32_t            clipcount;
    void            *bitmap;
    uint32_t           global_alpha;
};

/* Raw VBI */
struct v4l2_vbi_format {
    uint32_t    sampling_rate;      /* in 1 Hz */
    uint32_t    offset;
    uint32_t    samples_per_line;
    uint32_t    sample_format;      /* V4L2_PIX_FMT_* */
    int32_t     start[2];
    uint32_t    count[2];
    uint32_t    flags;          /* V4L2_VBI_* */
    uint32_t    reserved[2];        /* must be zero */
};

struct v4l2_sliced_vbi_format {
    uint16_t   service_set;
    /* service_lines[0][...] specifies lines 0-23 (1-23 used) of the first field
       service_lines[1][...] specifies lines 0-23 (1-23 used) of the second field
                 (equals frame lines 313-336 for 625 line video
                  standards, 263-286 for 525 line standards) */
    uint16_t   service_lines[2][24];
    uint32_t   io_size;
    uint32_t   reserved[2];            /* must be zero */
};

/**
 * struct v4l2_plane_pix_format - additional, per-plane format definition
 * @sizeimage:      maximum size in bytes required for data, for which
 *          this plane will be used
 * @bytesperline:   distance in bytes between the leftmost pixels in two
 *          adjacent lines
 */
struct v4l2_plane_pix_format {
    uint32_t        sizeimage;
    uint16_t        bytesperline;
    uint16_t        reserved[7];
} __attribute__ ((packed));

/**
 * struct v4l2_pix_format_mplane - multiplanar format definition
 * @width:      image width in pixels
 * @height:     image height in pixels
 * @pixelformat:    little endian four character code (fourcc)
 * @field:      field order (for interlaced video)
 * @colorspace:     supplemental to pixelformat
 * @plane_fmt:      per-plane information
 * @num_planes:     number of planes for this format
 */
struct v4l2_pix_format_mplane {
    uint32_t                width;
    uint32_t                height;
    uint32_t                pixelformat;
    enum v4l2_field         field;
    enum v4l2_colorspace        colorspace;

    struct v4l2_plane_pix_format    plane_fmt[VIDEO_MAX_PLANES];
    uint8_t             num_planes;
    uint8_t             reserved[11];
} __attribute__ ((packed));

/**
 * struct v4l2_format - stream data format
 * @type:   type of the data stream
 * @pix:    definition of an image format
 * @pix_mp: definition of a multiplanar image format
 * @win:    definition of an overlaid image
 * @vbi:    raw VBI capture or output parameters
 * @sliced: sliced VBI capture or output parameters
 * @raw_data:   placeholder for future extensions and custom formats
 */
struct v4l2_format {
    enum v4l2_buf_type type;
    union {
        struct v4l2_pix_format      pix;     /* V4L2_BUF_TYPE_VIDEO_CAPTURE */
        struct v4l2_pix_format_mplane   pix_mp;  /* V4L2_BUF_TYPE_VIDEO_CAPTURE_MPLANE */
        struct v4l2_window      win;     /* V4L2_BUF_TYPE_VIDEO_OVERLAY */
        struct v4l2_vbi_format      vbi;     /* V4L2_BUF_TYPE_VBI_CAPTURE */
        struct v4l2_sliced_vbi_format   sliced;  /* V4L2_BUF_TYPE_SLICED_VBI_CAPTURE */
        uint8_t raw_data[200];                   /* user-defined */
    } fmt;
};

enum v4l2_ctrl_type {
    V4L2_CTRL_TYPE_INTEGER       = 1,
    V4L2_CTRL_TYPE_BOOLEAN       = 2,
    V4L2_CTRL_TYPE_MENU      = 3,
    V4L2_CTRL_TYPE_BUTTON        = 4,
    V4L2_CTRL_TYPE_INTEGER64     = 5,
    V4L2_CTRL_TYPE_CTRL_CLASS    = 6,
    V4L2_CTRL_TYPE_STRING        = 7,
    V4L2_CTRL_TYPE_BITMASK       = 8,
};

/*  Used in the VIDIOC_QUERYCTRL ioctl for querying controls */
struct v4l2_queryctrl {
    uint32_t             id;
    enum v4l2_ctrl_type  type;
    uint8_t          name[32];  /* Whatever */
    int32_t          minimum;   /* Note signedness */
    int32_t          maximum;
    int32_t          step;
    int32_t          default_value;
    uint32_t                flags;
    uint32_t             reserved[2];
};
#endif
