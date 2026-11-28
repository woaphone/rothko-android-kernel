/* SPDX-License-Identifier: GPL-2.0 */

#ifndef __CPUIDLE_PSCI_H
#define __CPUIDLE_PSCI_H

struct device_node;
struct generic_pm_domain;

void psci_set_domain_state(struct generic_pm_domain *pd, unsigned int state_idx,
			   u32 state);
int psci_dt_parse_state_node(struct device_node *np, u32 *state);

typedef void (*mt6989_lpm_suspend_fn)(unsigned int cpu, bool enter);
void mt6989_lpm_register_suspend_hook(mt6989_lpm_suspend_fn fn);
void mt6989_lpm_suspend_source(unsigned int cpu, bool enter);

#endif /* __CPUIDLE_PSCI_H */
