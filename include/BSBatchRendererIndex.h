#pragma once

// PC TLS +0x2bc selects a batch renderer, not a Windows thread ID.
// The main draw path uses slot zero; workers take their slot from the task.
extern thread_local unsigned BSBatchRendererIndex;
