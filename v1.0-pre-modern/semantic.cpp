// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

#include "stdafx.h"
#include "chat.h"

#include "common.h"
#include "traj.h"
#include "spline.h"
#include "bbox.h"
#include "pe.h"
#include "dib.h"
#include "avatar.h"
#include "balloon.h"
#include "backdrop.h"
#include "panel.h"
#include "chatprot.h"

double randfloat();
int CheckWord(const char *buff, const char *substr);

void AddSemantics(CPanel *p, const char *words) {
	if (CheckWord(words, "Ohio")) {
		double r = randfloat();
		p->m_backDrop.m_mode = BF_NOZOOM;
		if (r < 0.0) {
			p->m_backDrop.m_mode = BF_NOZOOM;
			p->m_backDrop.m_backID = 9;
		} else if (r < 0.0) {
			p->m_backDrop.m_mode = BF_NOZOOM;
			p->m_backDrop.m_backID = 13;
		}
	}
}

void HackLeft(CPanel *p) {
	POSITION pos;
	pos = p->m_elements.GetHeadPosition();
	int minX = 4900;
	while (pos) {
		CBalloon *b = (CBalloon *) p->m_elements.GetNext(pos);
		RECT r;
		b->GetBBox(&r);
		minX = min(r.left, minX);
	}

	pos = p->m_bodies.GetHeadPosition();
	while (pos) {
		CBody *b = (CBody *) p->m_bodies.GetNext(pos);
		RECT r;
		b->GetBBox(&r);
		minX = min(r.left, minX);
	}

	pos = p->m_elements.GetHeadPosition();
	while (pos) {
		CBalloon *b = (CBalloon *) p->m_elements.GetNext(pos);
		RECT r;
		b->GetBBox(&r);
		r.left -= minX;
		r.right -= minX;
		b->SetBBox(r.left, r.bottom, r.right, r.top);
		b->m_routeRgn.Left -= minX;
		b->m_routeRgn.Right -= minX;
	}

	pos = p->m_bodies.GetHeadPosition();
	while (pos) {
		CBody *b = (CBody *) p->m_bodies.GetNext(pos);
		RECT r;
		b->GetBBox(&r);
		r.left -= minX;
		r.right -= minX;
		b->m_arrowX -= minX;
		b->SetBBox(r.left, r.bottom, r.right, r.top);
	}
}

void PostSemantics(CPanel *p, const char *words) {
	if (CheckWord(words, "OXio")) {
		CAvatarX *av = GetAvatar(10);
		CBody *bdy = av->GetBodyFromEmotion(CEmotion(0.0, 0.0));		// SIGGRAPH PIX Hack
		HackLeft(p);
		bdy->SetBBox(3500, -4860, 4200, -4000);
		bdy->m_flip = TRUE;
		bdy->m_arrowX = (bdy->m_bbox.Left + bdy->m_bbox.Right) / 2;
		p->m_bodies.AddTail(bdy);
		CBalloon *newBalloon = new CBWoodringMini("What's round on the ends and hi in the middle?", NULL);
		newBalloon->m_speaker = bdy;
		newBalloon->SetBBox(3000, -4000, 4800, -2800);
		RECT bbox;
		newBalloon->GetCloudBBox(&bbox);
		newBalloon->m_routeRgn.Left = (short) bbox.left;
		newBalloon->m_routeRgn.Right = (short) bbox.right;
	    p->m_elements.AddTail(newBalloon);	// add balloon to panel
		p->m_backDrop.m_mode = BF_NOZOOM;
	}
}

// Trace harness below: JSONL geometry dump for the web port oracle, active only under /trace.

#include "trace.h"
#include <stdarg.h>

BOOL g_bTraceMode = FALSE;
char g_traceScriptPath[MAX_PATH];
char g_traceOutPath[MAX_PATH];

static FILE *s_traceFp = NULL;
static int s_panelSeq = 0;

BOOL TraceOpen(const char *outPath) {
	s_traceFp = fopen(outPath, "w");
	s_panelSeq = 0;
	return (s_traceFp != NULL);
}

void TraceClose() {
	if (s_traceFp) fclose(s_traceFp);
	s_traceFp = NULL;
}

void TraceEmit(const char *fmt, ...) {
	if (!s_traceFp) return;
	va_list ap;
	va_start(ap, fmt);
	vfprintf(s_traceFp, fmt, ap);
	va_end(ap);
	fputc('\n', s_traceFp);
	fflush(s_traceFp);
}

void TraceJsonEscape(const char *in, int len, char *out, int outCap) {
	if (len < 0) len = in ? strlen(in) : 0;
	int o = 0;
	for (int i = 0; i < len && o < outCap - 7; i++) {
		unsigned char c = (unsigned char) in[i];
		if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = c; }
		else if (c < 0x20) o += sprintf(out + o, "\\u%04x", c);
		else out[o++] = c;
	}
	out[o] = '\0';
}

CSize TraceGetTextExtent(CDC *dc, const char *str, int len) {
	CSize sz = dc->GetTextExtent(str, len);
	if (s_traceFp) {
		LOGFONT lf;
		memset(&lf, 0, sizeof(lf));
		HGDIOBJ hFont = ::GetCurrentObject(dc->GetSafeHdc(), OBJ_FONT);
		if (hFont) ::GetObject(hFont, sizeof(lf), &lf);
		char esc[4096];
		TraceJsonEscape(str, len, esc, sizeof(esc));
		TraceEmit("{\"type\":\"textExtent\",\"str\":\"%s\",\"cx\":%d,\"cy\":%d,\"fontHeight\":%d,\"fontFace\":\"%s\"}",
			esc, (int) sz.cx, (int) sz.cy, (int) lf.lfHeight, lf.lfFaceName);
	}
	return sz;
}

void TracePanelDecision(BOOL cloned, UINT speakerID, const char *words) {
	if (!s_traceFp) return;
	char esc[4096];
	TraceJsonEscape(words, -1, esc, sizeof(esc));
	TraceEmit("{\"type\":\"panelDecision\",\"cloned\":%d,\"speaker\":%u,\"words\":\"%s\"}", cloned ? 1 : 0, speakerID, esc);
}

void TracePanelRetry() {
	TraceEmit("{\"type\":\"panelRetry\"}");
}

static void TraceBody(int panelIdx, int i, CBody *bdy) {
	int poseFace = -1, poseTorso = -1;
	if (bdy->GetClass() == BC_BODYDOUBLE) {
		CBodyDouble *bd = (CBodyDouble *) bdy;
		if (bd->m_faceRec) poseFace = bd->m_faceRec->poseID;
		if (bd->m_torsoRec) poseTorso = bd->m_torsoRec->poseID;
	} else {
		CBodySingle *bs = (CBodySingle *) bdy;
		poseFace = bs->m_bodyRec ? bs->GetPoseID() : -2;
	}
	TraceEmit("{\"type\":\"body\",\"panel\":%d,\"i\":%d,\"avatarId\":%u,\"flip\":%d,\"requested\":%d,\"arrowX\":%d,\"bbox\":[%d,%d,%d,%d],\"bodyClass\":%d,\"poseFace\":%d,\"poseTorso\":%d}",
		panelIdx, i, bdy->m_avatarID, (int) bdy->m_flip, (int) bdy->m_requested, (int) bdy->m_arrowX,
		(int) bdy->m_bbox.Left, (int) bdy->m_bbox.Bottom, (int) bdy->m_bbox.Right, (int) bdy->m_bbox.Top,
		(int) bdy->GetClass(), poseFace, poseTorso);
}

static void TraceBalloon(int panelIdx, int i, CBalloon *b) {
	char esc[4096];
	TraceJsonEscape(b->m_str, -1, esc, sizeof(esc));
	TraceEmit("{\"type\":\"balloon\",\"panel\":%d,\"i\":%d,\"speaker\":%d,\"peType\":%d,\"bbox\":[%d,%d,%d,%d],\"trueBox\":[%d,%d,%d,%d],\"routeRgn\":[%d,%d],\"text\":\"%s\"}",
		panelIdx, i, b->m_speaker ? (int) b->m_speaker->m_avatarID : -1, b->GetType(),
		(int) b->m_bbox.Left, (int) b->m_bbox.Bottom, (int) b->m_bbox.Right, (int) b->m_bbox.Top,
		(int) b->m_trueBox.Left, (int) b->m_trueBox.Bottom, (int) b->m_trueBox.Right, (int) b->m_trueBox.Top,
		(int) b->m_routeRgn.Left, (int) b->m_routeRgn.Right, esc);
	if (b->m_fInfo) {
		CFormatInfo *f = b->m_fInfo;
		char lines[2048];
		int o = sprintf(lines, "[");
		for (int k = 0; k < (int) f->nLines && o < (int) sizeof(lines) - 48; k++)
			o += sprintf(lines + o, "%s[%d,%d,%d]", k ? "," : "", f->lengths[k], f->widths[k], f->leftX[k]);
		sprintf(lines + o, "]");
		TraceEmit("{\"type\":\"balloonFormat\",\"panel\":%d,\"i\":%d,\"nLines\":%d,\"maxWidth\":%d,\"fbox\":[%d,%d,%d,%d],\"shifted\":%d,\"lines\":%s}",
			panelIdx, i, (int) f->nLines, f->maxWidth,
			(int) f->m_bbox.Left, (int) f->m_bbox.Bottom, (int) f->m_bbox.Right, (int) f->m_bbox.Top,
			f->m_shifted ? 1 : 0, lines);
	}
	if (b->m_spline) {
		CSpline *s = b->m_spline;
		char pts[4096];
		int o = sprintf(pts, "[");
		for (int k = 0; k < s->nCps && o < (int) sizeof(pts) - 48; k++)
			o += sprintf(pts + o, "%s[%ld,%ld]", k ? "," : "", s->cps[k].x, s->cps[k].y);
		sprintf(pts + o, "]");
		TraceEmit("{\"type\":\"balloonSpline\",\"panel\":%d,\"i\":%d,\"closed\":%d,\"nCps\":%d,\"cps\":%s}",
			panelIdx, i, s->closed ? 1 : 0, s->nCps, pts);
	}
}

void TracePanelCommit(CPanel *p) {
	if (!s_traceFp || !p) return;
	int idx = s_panelSeq++;
	TraceEmit("{\"type\":\"panel\",\"panel\":%d,\"seed\":%u,\"hasBorder\":%d,\"backdropId\":%d,\"backdropMode\":%d,\"nBodies\":%d,\"nElements\":%d}",
		idx, p->m_seed, p->m_hasBorder ? 1 : 0, (int) p->m_backDrop.m_backID, (int) p->m_backDrop.m_mode,
		(int) p->m_bodies.GetCount(), (int) p->m_elements.GetCount());
	POSITION pos = p->m_bodies.GetHeadPosition();
	int i = 0;
	while (pos)
		TraceBody(idx, i++, (CBody *) p->m_bodies.GetNext(pos));
	pos = p->m_elements.GetHeadPosition();
	i = 0;
	while (pos) {
		CPanelElement *pe = (CPanelElement *) p->m_elements.GetNext(pos);
		if (pe->GetType() & PE_BALLOON)
			TraceBalloon(idx, i, (CBalloon *) pe);
		else
			TraceEmit("{\"type\":\"element\",\"panel\":%d,\"i\":%d,\"peType\":%d,\"bbox\":[%d,%d,%d,%d]}",
				idx, i, pe->GetType(),
				(int) pe->m_bbox.Left, (int) pe->m_bbox.Bottom, (int) pe->m_bbox.Right, (int) pe->m_bbox.Top);
		i++;
	}
}

void TraceEmotionChoice(CAvatarX *av, CEmotionOpts *opts) {
	if (!s_traceFp || !av || !opts) return;
	char optsBuf[1024];
	int o = sprintf(optsBuf, "[");
	for (int k = 0; k < (int) opts->m_nOpts && o < (int) sizeof(optsBuf) - 64; k++)
		o += sprintf(optsBuf + o, "%s[%.6f,%.6f,%d]", k ? "," : "",
			(double) opts->m_emotions[k].m_emotion, (double) opts->m_emotions[k].m_intensity, (int) opts->m_priorities[k]);
	sprintf(optsBuf + o, "]");
	UCHAR face = 0, torso = 0, req = 0;
	av->GetIndices(face, torso, req);
	TraceEmit("{\"type\":\"emotion\",\"avatarId\":%u,\"opts\":%s,\"faceIndex\":%d,\"torsoIndex\":%d,\"requested\":%d}",
		av->m_avatarID, optsBuf, (int) face, (int) torso, (int) req);
}
