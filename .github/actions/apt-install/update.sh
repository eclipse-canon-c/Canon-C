#!/usr/bin/env bash
# .github/actions/apt-install/update.sh
#
# `apt-get update` that does not wait for an index that stops coming
# (VERIFY-344): the install action's, and that of the steps in 1, 2 and 3
# that install Ubuntu's packages themselves. On 2026-12-24 Azure's mirror
# gave a runner none of Ubuntu's indexes, and Canonical's archive stalled in
# the middle of them. apt sets no limit to an update, which takes one to six
# seconds, and GitHub ended the step after its thirty minutes (20 · ThreadX
# #14, VERIFY-343's close). Here a try has two minutes, and there are three.
# --error-on=any fails a try that has not got every index: apt warns of a
# missing one and goes on, to fail later, at the install.
#
# Microsoft's package repository, which GitHub's images add to Ubuntu's, is
# taken off apt's list first. No job installs anything from it, and one
# failed because it refused its index, "403 Forbidden" (VERIFY-314's close).
set -u
sudo rm -f /etc/apt/sources.list.d/microsoft-prod.*
for try in 1 2 3; do
    if sudo timeout -k 10 "${APT_UPDATE_LIMIT:-120}" apt-get update --error-on=any; then
        exit 0
    fi
    echo "apt-get update: try $try of 3, no index in time or an error"
done
echo "::error title=apt-get update::it failed, three times"
exit 1
