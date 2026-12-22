#!/bin/bash
mkdir -p /tmp/wrap
for t in arm-none-eabi-gcc arm-none-eabi-g++; do
printf '#!/bin/bash\n{ echo "@@CWD $PWD"; /opt/devkitpro/devkitARM/bin/%s -### "$@" 2>&1; } >> /t/trace.log\nexec /opt/devkitpro/devkitARM/bin/%s "$@"\n' $t $t > /tmp/wrap/$t
done
for t in arm-none-eabi-objcopy arm-none-eabi-gcc-ar bin2s grit ndstool cp; do
r=$(PATH=/opt/devkitpro/devkitARM/bin:/opt/devkitpro/tools/bin:$PATH command -v $t)
printf '#!/bin/bash\n{ echo "@@CWD $PWD"; printf "@@TOOL %s"; printf " %%q" "$@"; echo; } >> /t/trace.log\nexec %s "$@"\n' $t $r > /tmp/wrap/$t
done
chmod +x /tmp/wrap/*
sed -i 's#^export PATH.*#&\nexport PATH := /tmp/wrap:$(PATH)#' /opt/devkitpro/devkitARM/base_tools /opt/devkitpro/devkitARM/ds_rules
rm -f /t/trace.log
make -C code clean > /dev/null
make -C code
