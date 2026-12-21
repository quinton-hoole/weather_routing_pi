#!/bin/bash
#
# Temporary hack to handle .uploadrc  and local-build.rc when used for
# PYTHONPATH and git-push

# On CircleCI, publish only from master and from tag (release) builds.
if [ -n "$CIRCLECI" ] && [ -z "$CIRCLE_TAG" ] && [ "$CIRCLE_BRANCH" != "master" ]; then
    echo "Not pushing metadata: CircleCI build of branch '$CIRCLE_BRANCH' (only master and tags publish)."
    exit 0
fi

here=$(cd $(dirname $0); pwd -P)
if [ -f ~/.config/local-build.rc ]; then source ~/.config/local-build.rc; fi
if [ -f ~/.uploadrc ]; then source ~/.uploadrc; fi
cd $here
python3 git-push $@

