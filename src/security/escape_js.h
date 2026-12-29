/* security/escape_js: the PAGE's JS esc(), single truth.
   The browser renders messages client-side, so PAGE needs the
   escape in JS; this header is where that definition lives, in
   the security module beside the C tc_escape_html (escape.h),
   instead of inline in teamserver.c's PAGE string. teamserver.c
   splices TC_ESCAPE_JS into PAGE unchanged, so the served page
   bytes are identical to the old inline definition (golden
   freeze). tests/security_escape_test.c pins parity: every
   entity tc_escape_html emits must appear in this snippet, so
   the C and JS copies cannot drift apart silently.
   UI components under src/ui/components/ still carry their own
   esc copies; wiring those is their owners' slice. */
#ifndef TC_SECURITY_ESCAPE_JS_H
#define TC_SECURITY_ESCAPE_JS_H

/* Defines: const esc = s => escaped string, escaping
   & < > " ' to &amp; &lt; &gt; &quot; &#39; -- exactly the
   tc_escape_html entity set. No trailing newline; the caller
   concatenates it into the PAGE script. */
#define TC_ESCAPE_JS \
  "const esc=s=>s.replace(/[&<>]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;'}[c])).replace(/\"/g,'&quot;').replace(/'/g,'&#39;');"

#endif
