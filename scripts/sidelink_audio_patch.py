#!/usr/bin/env python3
"""Lend the existing I2S output to voice memo, avoiding two competing audio drivers."""
from pathlib import Path
import sys
p=Path(sys.argv[1]);s=p.read_text()
if 'borrowSideLinkOutput' not in s:
    s=s.replace('    void beginRttl(const void *data, uint32_t len)\n    {', '    void beginRttl(const void *data, uint32_t len)\n    {\n        if (sideLinkOwnsOutput) return;',1)
    s=s.replace('    void readAloud(const char *text)\n    {','    void readAloud(const char *text)\n    {\n        if (sideLinkOwnsOutput) return;',1)
    s=s.replace('    void stop()\n    {','    void stop()\n    {\n        if (sideLinkOwnsOutput) return;',1)
    methods='''    // SideLink audio lease: short alerts never seize an active voice memo session.
    AudioOutputI2S *borrowSideLinkOutput()
    {
        if (sideLinkOwnsOutput || !audioOut) return nullptr;
        stop();
        audioOut->stop(); // release clocks/pins before a memo I2S channel owns them
        sideLinkOwnsOutput = true;
        setCPUFast(true);
        return audioOut.get();
    }
    void releaseSideLinkOutput()
    {
        if (!sideLinkOwnsOutput) return;
        if (audioOut) { audioOut->stop(); audioOut->SetGain(0.2); }
        sideLinkOwnsOutput = false;
        setCPUFast(false);
    }

'''
    s=s.replace('  protected:\n',methods+'  protected:\n',1)
    s=s.replace('  private:\n','  private:\n    bool sideLinkOwnsOutput = false;\n',1)
    if s.count('if (sideLinkOwnsOutput) return;') != 3:
        raise SystemExit('AudioThread layout changed; refusing incomplete audio lease patch')
    p.write_text(s)
print('SideLink exclusive I2S output lease applied')

