// Trace harness for the web port oracle; inert unless /trace <script> <out.jsonl> set g_bTraceMode.

#ifndef TRACE_H
#define TRACE_H

extern BOOL g_bTraceMode;
extern char g_traceScriptPath[];
extern char g_traceOutPath[];

BOOL TraceOpen(const char *outPath);
void TraceClose();
void TraceEmit(const char *fmt, ...);
void TraceJsonEscape(const char *in, int len, char *out, int outCap);

CSize TraceGetTextExtent(CDC *dc, const char *str, int len);
void TracePanelDecision(BOOL cloned, UINT speakerID, const char *words);
void TracePanelRetry();
void TracePanelCommit(class CPanel *panel);
void TraceEmotionChoice(class CAvatarX *av, class CEmotionOpts *opts);

#endif
