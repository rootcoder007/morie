/* SPDX-License-Identifier: AGPL-3.0-or-later
 *
 * The one thing the vendored post-quantum cores expect from their host.
 *
 * In the R package ::rmbl::check_interrupt() polls R's interrupt flag so a long
 * signing run can be cancelled from the console. There is no R here, and a
 * library called from Python must not spin on anything of R's, so it does
 * nothing. Everything else in the cores is self-contained.
 */
#ifndef RMBL_HOST_H
#define RMBL_HOST_H

namespace rmbl {

inline void check_interrupt() {}

}  // namespace rmbl

#endif
