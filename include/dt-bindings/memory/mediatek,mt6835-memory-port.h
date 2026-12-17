/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2022 MediaTek Inc.
 * Author: Jianjiao Zeng <jianjiao.zeng@mediatek.com>
 * Copyright (c) 2026 Haipeng Lin <jimmie.lin@gmail.com>
 *
 * IOMMU port IDs of the MediaTek MT6835 multimedia IOMMU.
 *
 * Larbs keep their hardware numbers.
 */
#ifndef _DT_BINDINGS_MEMORY_MEDIATEK_MT6835_MEMORY_PORT_H_
#define _DT_BINDINGS_MEMORY_MEDIATEK_MT6835_MEMORY_PORT_H_

#include <dt-bindings/memory/mtk-memory-port.h>

#define SMI_L0_ID		(0)
#define SMI_L1_ID		(1)
#define SMI_L2_ID		(2)
#define SMI_L4_ID		(4)
#define SMI_L7_ID		(7)
#define SMI_L9_ID		(9)
#define SMI_L13_ID		(13)
#define SMI_L16_ID		(16)
#define SMI_L17_ID		(17)
#define SMI_L20_ID		(20)

/*
 * The MM IOMMU addresses 16 GiB, split into four 4 GiB regions. All the ports
 * of a larb share a region, and no buffer crosses a region boundary.
 *
 * modules		dma-address-region	larbs
 * disp/mdp		0 ~ 4G			larb0/1/2
 * vcodec		4G ~ 8G			larb4/7
 * imgsys/cam/fdvt	8G ~ 12G		larb9/13/16/17/20
 *
 * The display larbs' (larb0/1) ports only translate once the secure world
 * enables them.
 */

/* larb0 -- disp */
#define M4U_L0_P0_DISP_POSTMASK0		MTK_M4U_ID(SMI_L0_ID, 0)
#define M4U_L0_P1_DISP_OVL0_RDMA0		MTK_M4U_ID(SMI_L0_ID, 1)
#define M4U_L0_P2_DISP_OVL0_RDMA0_HDR		MTK_M4U_ID(SMI_L0_ID, 2)
#define M4U_L0_P3_DISP_WDMA0			MTK_M4U_ID(SMI_L0_ID, 3)
#define M4U_L0_P4_DISP_FAKE1			MTK_M4U_ID(SMI_L0_ID, 4)

/* larb1 -- disp */
#define M4U_L1_P0_DISP_RDMA0			MTK_M4U_ID(SMI_L1_ID, 0)
#define M4U_L1_P1_DISP_OVL1_2L_RDMA0		MTK_M4U_ID(SMI_L1_ID, 1)
#define M4U_L1_P2_DISP_OVL1_2L_RDMA0_HDR	MTK_M4U_ID(SMI_L1_ID, 2)
#define M4U_L1_P3_DISP_UFBC_WDMA0		MTK_M4U_ID(SMI_L1_ID, 3)
#define M4U_L1_P4_DISP_FAKE1			MTK_M4U_ID(SMI_L1_ID, 4)

/* larb2 -- mdp */
#define M4U_L2_P0_MDP_RDMA0			MTK_M4U_ID(SMI_L2_ID, 0)
#define M4U_L2_P1_MDP_WROT0			MTK_M4U_ID(SMI_L2_ID, 1)
#define M4U_L2_P2_MDP_WROT2			MTK_M4U_ID(SMI_L2_ID, 2)
#define M4U_L2_P3_MDP_FAKE0			MTK_M4U_ID(SMI_L2_ID, 3)

/* larb4 -- vdec */
#define M4U_L4_P0_HW_VDEC_MC_EXT		MTK_M4U_ID(SMI_L4_ID, 0)
#define M4U_L4_P2_HW_VDEC_PP_EXT		MTK_M4U_ID(SMI_L4_ID, 2)
#define M4U_L4_P3_HW_VDEC_PRED_RD_EXT		MTK_M4U_ID(SMI_L4_ID, 3)
#define M4U_L4_P4_HW_VDEC_PRED_WR_EXT		MTK_M4U_ID(SMI_L4_ID, 4)
#define M4U_L4_P5_HW_VDEC_PPWRAP_EXT		MTK_M4U_ID(SMI_L4_ID, 5)
#define M4U_L4_P6_HW_VDEC_TILE_EXT		MTK_M4U_ID(SMI_L4_ID, 6)
#define M4U_L4_P7_HW_VDEC_VLD_EXT		MTK_M4U_ID(SMI_L4_ID, 7)
#define M4U_L4_P8_HW_VDEC_VLD2_EXT		MTK_M4U_ID(SMI_L4_ID, 8)
#define M4U_L4_P9_HW_VDEC_AVC_MV_EXT		MTK_M4U_ID(SMI_L4_ID, 9)

/* larb7 -- venc, jpgenc */
#define M4U_L7_P0_VENC_RCPU			MTK_M4U_ID(SMI_L7_ID, 0)
#define M4U_L7_P1_VENC_REC			MTK_M4U_ID(SMI_L7_ID, 1)
#define M4U_L7_P2_VENC_BSDMA			MTK_M4U_ID(SMI_L7_ID, 2)
#define M4U_L7_P3_VENC_SV_COMV			MTK_M4U_ID(SMI_L7_ID, 3)
#define M4U_L7_P4_VENC_RD_COMV			MTK_M4U_ID(SMI_L7_ID, 4)
#define M4U_L7_P5_VENC_CUR_LUMA			MTK_M4U_ID(SMI_L7_ID, 5)
#define M4U_L7_P6_VENC_CUR_CHROMA		MTK_M4U_ID(SMI_L7_ID, 6)
#define M4U_L7_P7_VENC_REF_LUMA			MTK_M4U_ID(SMI_L7_ID, 7)
#define M4U_L7_P8_VENC_REF_CHROMA		MTK_M4U_ID(SMI_L7_ID, 8)
#define M4U_L7_P9_JPGENC_Y_RDMA			MTK_M4U_ID(SMI_L7_ID, 9)
#define M4U_L7_P10_JPGENC_C_RDMA		MTK_M4U_ID(SMI_L7_ID, 10)
#define M4U_L7_P11_JPGENC_Q_TABLE		MTK_M4U_ID(SMI_L7_ID, 11)
#define M4U_L7_P12_JPGENC_BSDMA			MTK_M4U_ID(SMI_L7_ID, 12)

/* larb9 -- imgsys */
#define M4U_L9_P0_IMGI_D1			MTK_M4U_ID(SMI_L9_ID, 0)
#define M4U_L9_P1_IMGBI_D1			MTK_M4U_ID(SMI_L9_ID, 1)
#define M4U_L9_P2_DMGI_D1			MTK_M4U_ID(SMI_L9_ID, 2)
#define M4U_L9_P3_UFDI_D1			MTK_M4U_ID(SMI_L9_ID, 3)
#define M4U_L9_P4_LCEI_D1			MTK_M4U_ID(SMI_L9_ID, 4)
#define M4U_L9_P5_SMTI_D1			MTK_M4U_ID(SMI_L9_ID, 5)
#define M4U_L9_P6_SMTO_D2			MTK_M4U_ID(SMI_L9_ID, 6)
#define M4U_L9_P7_SMTO_D1			MTK_M4U_ID(SMI_L9_ID, 7)
#define M4U_L9_P8_CRZO_D1			MTK_M4U_ID(SMI_L9_ID, 8)
#define M4U_L9_P9_IMG3O_D1			MTK_M4U_ID(SMI_L9_ID, 9)
#define M4U_L9_P10_VIPI_D1			MTK_M4U_ID(SMI_L9_ID, 10)
#define M4U_L9_P11_SMTI_D5			MTK_M4U_ID(SMI_L9_ID, 11)
#define M4U_L9_P12_TIMGO_D1			MTK_M4U_ID(SMI_L9_ID, 12)

/* larb13 -- camsv */
#define M4U_L13_P6_CAMSV_TOP_1_IMGO		MTK_M4U_ID(SMI_L13_ID, 6)
#define M4U_L13_P7_CAMSV_TOP_2_IMGO		MTK_M4U_ID(SMI_L13_ID, 7)
#define M4U_L13_P8_CAMSV_TOP_3_IMGO		MTK_M4U_ID(SMI_L13_ID, 8)
#define M4U_L13_P11_FAKE			MTK_M4U_ID(SMI_L13_ID, 11)

/* larb16 -- cam (raw A) */
#define M4U_L16_P0_IMGO_R1_A			MTK_M4U_ID(SMI_L16_ID, 0)
#define M4U_L16_P1_RRZO_R1_A			MTK_M4U_ID(SMI_L16_ID, 1)
#define M4U_L16_P2_CQI_R1_A			MTK_M4U_ID(SMI_L16_ID, 2)
#define M4U_L16_P3_BPCI_R1_A			MTK_M4U_ID(SMI_L16_ID, 3)
#define M4U_L16_P4_YUVO_R1_A			MTK_M4U_ID(SMI_L16_ID, 4)
#define M4U_L16_P5_UFDI_R2_A			MTK_M4U_ID(SMI_L16_ID, 5)
#define M4U_L16_P6_RAWI_R2_A			MTK_M4U_ID(SMI_L16_ID, 6)
#define M4U_L16_P7_RAWI_R3_A			MTK_M4U_ID(SMI_L16_ID, 7)
#define M4U_L16_P8_AAO_R1_A			MTK_M4U_ID(SMI_L16_ID, 8)
#define M4U_L16_P9_AFO_R1_A			MTK_M4U_ID(SMI_L16_ID, 9)
#define M4U_L16_P10_FLKO_R1_A			MTK_M4U_ID(SMI_L16_ID, 10)
#define M4U_L16_P11_LCESO_R1_A			MTK_M4U_ID(SMI_L16_ID, 11)
#define M4U_L16_P12_CRZO_R1_A			MTK_M4U_ID(SMI_L16_ID, 12)
#define M4U_L16_P13_LTMSO_R1_A			MTK_M4U_ID(SMI_L16_ID, 13)
#define M4U_L16_P14_RSSO_R1_A			MTK_M4U_ID(SMI_L16_ID, 14)
#define M4U_L16_P15_AAHO_R1_A			MTK_M4U_ID(SMI_L16_ID, 15)
#define M4U_L16_P16_LSCI_R1_A			MTK_M4U_ID(SMI_L16_ID, 16)

/* larb17 -- cam (raw B) */
#define M4U_L17_P0_IMGO_R1_B			MTK_M4U_ID(SMI_L17_ID, 0)
#define M4U_L17_P1_RRZO_R1_B			MTK_M4U_ID(SMI_L17_ID, 1)
#define M4U_L17_P2_CQI_R1_B			MTK_M4U_ID(SMI_L17_ID, 2)
#define M4U_L17_P3_BPCI_R1_B			MTK_M4U_ID(SMI_L17_ID, 3)
#define M4U_L17_P4_YUVO_R1_B			MTK_M4U_ID(SMI_L17_ID, 4)
#define M4U_L17_P5_UFDI_R2_B			MTK_M4U_ID(SMI_L17_ID, 5)
#define M4U_L17_P6_RAWI_R2_B			MTK_M4U_ID(SMI_L17_ID, 6)
#define M4U_L17_P7_RAWI_R3_B			MTK_M4U_ID(SMI_L17_ID, 7)
#define M4U_L17_P8_AAO_R1_B			MTK_M4U_ID(SMI_L17_ID, 8)
#define M4U_L17_P9_AFO_R1_B			MTK_M4U_ID(SMI_L17_ID, 9)
#define M4U_L17_P10_FLKO_R1_B			MTK_M4U_ID(SMI_L17_ID, 10)
#define M4U_L17_P11_LCESO_R1_B			MTK_M4U_ID(SMI_L17_ID, 11)
#define M4U_L17_P12_CRZO_R1_B			MTK_M4U_ID(SMI_L17_ID, 12)
#define M4U_L17_P13_LTMSO_R1_B			MTK_M4U_ID(SMI_L17_ID, 13)
#define M4U_L17_P14_RSSO_R1_B			MTK_M4U_ID(SMI_L17_ID, 14)
#define M4U_L17_P15_AAHO_R1_B			MTK_M4U_ID(SMI_L17_ID, 15)
#define M4U_L17_P16_LSCI_R1_B			MTK_M4U_ID(SMI_L17_ID, 16)

/* larb20 -- fdvt */
#define M4U_L20_P0_FDVT_RDA			MTK_M4U_ID(SMI_L20_ID, 0)
#define M4U_L20_P1_FDVT_RDB			MTK_M4U_ID(SMI_L20_ID, 1)
#define M4U_L20_P2_FDVT_WRA			MTK_M4U_ID(SMI_L20_ID, 2)
#define M4U_L20_P3_FDVT_WRB			MTK_M4U_ID(SMI_L20_ID, 3)

#endif
