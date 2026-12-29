/*
 * Copyright (c) 2020 Intel Corporation
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Kernel Thread Local Storage APIs.
 *
 * Kernel APIs related to thread local storage.
 */

#ifndef ZEPHYR_KERNEL_INCLUDE_KERNEL_TLS_H_
#define ZEPHYR_KERNEL_INCLUDE_KERNEL_TLS_H_

#include <string.h>
#include <zephyr/linker/linker-defs.h>
#include <zephyr/sys/util.h>

/** @brief Required alignment of the TLS block. */
static inline FUNC_NO_STACK_PROTECTOR size_t z_tls_data_align(void)
{
#ifdef __IAR_SYSTEMS_ICC__
	/* IAR accounts for padding in its TLS section sizes. */
	return 1U;
#else
	size_t align = MAX((uintptr_t)__tdata_align, (uintptr_t)__tbss_align);

#if defined(CONFIG_STACK_CANARIES_TLS_PREPEND)
	align = MAX(align, (uintptr_t)__stack_chk_align);
#endif
	return align;
#endif
}

/** @brief Align a descending stack to the TLS block's power-of-two alignment. */
static inline FUNC_NO_STACK_PROTECTOR char *z_tls_align_down(char *ptr)
{
	return UINT_TO_POINTER((uintptr_t)ptr & ~(z_tls_data_align() - 1U));
}

/** @brief Offset from the thread pointer on ABIs with a two-pointer TLS header. */
static inline size_t z_tls_data_offset(void)
{
	return MAX(2U * sizeof(uintptr_t), z_tls_data_align());
}

/**
 * @brief Return the total size of TLS data/bss areas
 *
 * This returns the total size of thread local storage (TLS)
 * data and bss areas as defined in the linker script.
 * Note that this does not include any architecture specific
 * bits required for proper functionality of TLS.
 *
 * @return Total size of TLS data/bss areas
 */
static inline FUNC_NO_STACK_PROTECTOR size_t z_tls_data_size(void)
{
#if defined(CONFIG_LD_LINKER_TEMPLATE)
	return (uintptr_t)__tls_size;
#elif defined(__IAR_SYSTEMS_ICC__)
	return (uintptr_t)__tdata_size + (uintptr_t)__tbss_size;
#else
	size_t size = ROUND_UP((uintptr_t)__tdata_size, (uintptr_t)__tbss_align);

	return ROUND_UP(size + (uintptr_t)__tbss_size, z_tls_data_align());
#endif
}

/**
 * @brief Copy the TLS data/bss areas into destination
 *
 * This copies the TLS data into destination and clear the area
 * of TLS bss size after the data section.
 *
 * @param dest Pointer to destination
 */
static inline FUNC_NO_STACK_PROTECTOR void z_tls_copy(char *dest)
{
	const size_t tdata_size = (uintptr_t)__tdata_size;
	size_t offset = 0U;

#if defined(CONFIG_STACK_CANARIES_TLS_PREPEND)
	/* The linker may insert padding between the guard and .tdata. */
	memcpy(dest, __stack_chk_start, (uintptr_t)__stack_chk_size);
	offset = (uintptr_t)__tdata_start - (uintptr_t)__stack_chk_start;
#endif
	/* Copy only initialized bytes. The rest of the block is padding and .tbss. */
	memcpy(dest + offset, __tdata_start, tdata_size);
	offset += tdata_size;
	memset(dest + offset, 0, z_tls_data_size() - offset);
}

#endif /* ZEPHYR_KERNEL_INCLUDE_KERNEL_TLS_H_ */
