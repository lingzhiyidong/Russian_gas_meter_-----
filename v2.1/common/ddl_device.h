/*******************************************************************************
* Copyright (C) 2018, Huada Semiconductor Co.,Ltd All rights reserved.
*
* This software is owned and published by:
* Huada Semiconductor Co.,Ltd ("HDSC").
*
* BY DOWNLOADING, INSTALLING OR USING THIS SOFTWARE, YOU AGREE TO BE BOUND
* BY ALL THE TERMS AND CONDITIONS OF THIS AGREEMENT.
*
* This software contains source code for use with HDSC
* components. This software is licensed by HDSC to be adapted only
* for use in systems utilizing HDSC components. HDSC shall not be
* responsible for misuse or illegal use of this software for devices not
* supported herein. HDSC is providing this software "AS IS" and will
* not be responsible for issues arising from incorrect user implementation
* of the software.
*
* Disclaimer:
* HDSC MAKES NO WARRANTY, EXPRESS OR IMPLIED, ARISING BY LAW OR OTHERWISE,
* REGARDING THE SOFTWARE (INCLUDING ANY ACOOMPANYING WRITTEN MATERIALS),
* ITS PERFORMANCE OR SUITABILITY FOR YOUR INTENDED USE, INCLUDING,
* WITHOUT LIMITATION, THE IMPLIED WARRANTY OF MERCHANTABILITY, THE IMPLIED
* WARRANTY OF FITNESS FOR A PARTICULAR PURPOSE OR USE, AND THE IMPLIED
* WARRANTY OF NONINFRINGEMENT.
* HDSC SHALL HAVE NO LIABILITY (WHETHER IN CONTRACT, WARRANTY, TORT,
* NEGLIGENCE OR OTHERWISE) FOR ANY DAMAGES WHATSOEVER (INCLUDING, WITHOUT
* LIMITATION, DAMAGES FOR LOSS OF BUSINESS PROFITS, BUSINESS INTERRUPTION,
* LOSS OF BUSINESS INFORMATION, OR OTHER PECUNIARY LOSS) ARISING FROM USE OR
* INABILITY TO USE THE SOFTWARE, INCLUDING, WITHOUT LIMITATION, ANY DIRECT,
* INDIRECT, INCIDENTAL, SPECIAL OR CONSEQUENTIAL DAMAGES OR LOSS OF DATA,
* SAVINGS OR PROFITS,
* EVEN IF Disclaimer HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
* YOU ASSUME ALL RESPONSIBILITIES FOR SELECTION OF THE SOFTWARE TO ACHIEVE YOUR
* INTENDED RESULTS, AND FOR THE INSTALLATION OF, USE OF, AND RESULTS OBTAINED
* FROM, THE SOFTWARE.
*
* This software may be replicated in part or whole for the licensed use,
* with the restriction that this Disclaimer and Copyright notice must be
* included with each copy of this software, whether used in part or whole,
* at all times.
*/
/******************************************************************************/
/** \file ddl_device.h
 **
 ** Device define
 ** @link SampleGroup Some description @endlink
 **
 **   - 2018-04-15
 **
 *****************************************************************************/

#ifndef  __DDL_DEVICE_H__
#define  __DDL_DEVICE_H__

/**
 *******************************************************************************
 ** \brief Global device series definition
 **
 ** \note 
 ******************************************************************************/
#define DDL_MCU_SERIES       DDL_DEVICE_SERIES_HC32L19X


/**
 *******************************************************************************
 ** \brief Global package definition
 **
 ** \note This definition is used for device package settings
 ******************************************************************************/
/* 注意：实际芯片为 HC32L196MCTA（LQFP80 / 72 IO）。
 * 但 DDL Rev1.4.0 的 ddl.h 只定义了 HC_C/HC_F/HC_J/HC_K 四种包型，没有 M/P，
 * 且 DDL_MCU_PACKAGE 在整个 DDL 中没有任何消费点（纯信息性宏），
 * 因此这里保持 HC_K 不影响编译与运行，仅作占位。*/
#define DDL_MCU_PACKAGE      DDL_DEVICE_PACKAGE_HC_K

#endif /* __DDL_DEVICE_H__ */

/*******************************************************************************
 * EOF (not truncated)                                                        
 ******************************************************************************/
