/* SPDX-License-Identifier: GPL-2.0 */
#ifndef _CCU_SUN60IW2_COMPAT_H_
#define _CCU_SUN60IW2_COMPAT_H_

#include <linux/io.h>
#include "ccu_common.h"
#include "ccu_div.h"
#include "ccu_gate.h"
#include "ccu_mp.h"
#include "ccu_mult.h"
#include "ccu_mux.h"

#define _SUNXI_CCU_MULT_MIN_MAX(_shift, _width, _min, _max) 	_SUNXI_CCU_MULT_OFFSET_MIN_MAX(_shift, _width, 1, _min, _max)

#define SUNXI_CCU_GATE_WITH_KEY(_struct, _name, _parent, _reg, _key, 				_gate, _flags) 	struct ccu_gate _struct = { 		.enable = _gate, 		.common = { 			.reg = _reg, 			.key_value = _key, 			.features = CCU_FEATURE_GATE_KEY, 			.hw.init = CLK_HW_INIT(_name, _parent, 					       &ccu_gate_ops, _flags), 		} 	}

#define SUNXI_CCU_M_WITH_MUX_GATE_KEY(_struct, _name, _parents, _reg, 				      _mshift, _mwidth, _muxshift, _muxwidth, 				      _key, _gate, _flags) 	struct ccu_div _struct = { 		.enable = _gate, 		.div = _SUNXI_CCU_DIV(_mshift, _mwidth), 		.mux = _SUNXI_CCU_MUX(_muxshift, _muxwidth), 		.common = { 			.reg = _reg, 			.key_value = _key, 			.features = CCU_FEATURE_UPDATE_BIT, 			.hw.init = CLK_HW_INIT_PARENTS(_name, _parents, 						       &ccu_div_ops, _flags), 		}, 	}

#define SUNXI_CCU_MP_WITH_MUX_GATE_NO_INDEX(_struct, _name, _parents, _reg, 					    _mshift, _mwidth, 					    _pshift, _pwidth, 					    _muxshift, _muxwidth, 					    _gate, _flags) 	struct ccu_mp _struct = { 		.enable = _gate, 		.m = _SUNXI_CCU_DIV(_mshift, _mwidth), 		.p = _SUNXI_CCU_DIV(_pshift, _pwidth), 		.mux = _SUNXI_CCU_MUX(_muxshift, _muxwidth), 		.common = { 			.reg = _reg, 			.features = CCU_FEATURE_DUAL_DIV, 			.hw.init = CLK_HW_INIT_PARENTS(_name, _parents, 						       &ccu_mp_ops, _flags), 		}, 	}

#define SUNXI_CCU_MUX_WITH_GATE_KEY(_struct, _name, _parents, _reg, 				    _shift, _width, _key, _gate, _flags) 	struct ccu_mux _struct = { 		.enable = _gate, 		.mux = _SUNXI_CCU_MUX(_shift, _width), 		.common = { 			.reg = _reg, 			.key_value = _key, 			.features = CCU_FEATURE_KEY_FIELD, 			.hw.init = CLK_HW_INIT_PARENTS(_name, _parents, 						       &ccu_mux_ops, _flags), 		}, 	}

static inline void sun60i_set_reg(void __iomem *addr, u32 val, u32 bw, u32 bs)
{
	u32 mask = (1U << bw) - 1U;
	u32 tmp = readl(addr);

	tmp &= ~(mask << bs);
	tmp |= (val & mask) << bs;
	writel(tmp, addr);
}

#endif /* _CCU_SUN60IW2_COMPAT_H_ */
