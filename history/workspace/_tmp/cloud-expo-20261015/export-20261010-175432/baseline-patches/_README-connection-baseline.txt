connection.py CLEAN BASELINE — how it was produced

Source of truth : xiaozhi-server/patches/upstream/connection-before-reply-limit.py
                  sha256 A1D6694197A2422D777A85CB55BECB63B66278C1D23588782F39DC98A8954386
Applied changes : only the 5 reply-limit hunks (install_reply_limit / reply_queue).
Removed         : the 15 lighting lines present in the working-tree copy
                  (line 45 import, 1143-1152 chat_messages refactor, 1163 guard init,
                   1209-1210 guard feed, 1232-1240 guard break + final flush).
Verification    : PATH A (upstream+reply-limit) === PATH B (workspace-lightning) byte-identical.
Result sha256   : 8D9B89652934CF4AE5277A70DEF3BB23CE2B954C68B096769EB13B3B534B2875
Working copy    : xiaozhi-server/patches/connection.py sha256 4419DF1D2BB0C882488B045E979061F25FE38273DA57971411D972CD642F177F (CONTAINS lighting, NOT used)