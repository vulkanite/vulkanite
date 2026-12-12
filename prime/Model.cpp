// SPDX-FileCopyrightText: Copyright (c) 2025-2026 Ingo Wald
// SPDX-License-Identifier: Apache-2.0
#include "prime/Model.h"
#include "prime/Group.h"
#include "prime/Context.h"

namespace vp {

  Model::Model(Context *context,
               const std::vector<Group *> &groups,
               const VPTransform *xfms)
    : context(context)
  {
    std::vector<VKNAccel> groupAccels;
    for (auto group : groups)
      groupAccels.push_back(group->vkn);
    this->vkn = vknInstanceAccelCreate(context->vkn,
                                   groups.size(),
                                   groupAccels.data());
    if (xfms) {
      // ours are columns, vulkanite's are rows
      std::vector<VKNFloat4x3> rows(groups.size());
      for (size_t i=0;i<groups.size();i++) {
        const VPTransform &xf = xfms[i];
        rows[i].v[0] = { xf.l.vx.x, xf.l.vy.x, xf.l.vz.x, xf.p.x };
        rows[i].v[1] = { xf.l.vx.y, xf.l.vy.y, xf.l.vz.y, xf.p.y };
        rows[i].v[2] = { xf.l.vx.z, xf.l.vy.z, xf.l.vz.z, xf.p.z };
      }
      vknSetTransformsHost(this->vkn,rows.data());
    }
    vknAccelBuild(this->vkn);
    vknBuildSBT(context->vkn);
  }
  
}
