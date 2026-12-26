/* Canonical unchanged short cases, shared by normal and experimental layout. */
#if !defined(SBB_LOCAL_FAST_ACCESS_ONLY)
    case OP_NOP:
        return ERR_OK;
    case OP_PUSH_I8:
        return push(ctx, (uint32_t)(int32_t)(int8_t)operands[0]);
    case OP_PUSH_I32:
    case OP_PUSH_F32:
        return push(ctx, rd32(operands));
#endif
#if !defined(SBB_LOCAL_FAST_PUSH_ONLY)
    case OP_LOAD_L:
        if (operands[0] >= VM_LOCALS) {
            return VM_OUT_OF_BOUNDS;
        }
        return push(ctx, ctx->locals[operands[0]]);
    case OP_STORE_L:
        if (operands[0] >= VM_LOCALS) {
            return VM_OUT_OF_BOUNDS;
        }
        if ((err = need(ctx, 1, 0)) != ERR_OK) {
            return err;
        }
        ctx->locals[operands[0]] = ctx->stack[--ctx->sp];
        return ERR_OK;
    case OP_LOAD_G: /* u8 index: always < 256 */
        return push(ctx, globals[operands[0]]);
    case OP_STORE_G:
        if ((err = need(ctx, 1, 0)) != ERR_OK) {
            return err;
        }
        globals[operands[0]] = ctx->stack[--ctx->sp];
        return ERR_OK;
#endif
