# MaWatch release plan
- Keep only original source, neutral examples, build/test tools and docs in a new public MIT repo on master.
- Verify version strings generated from current Git HEAD and real UTC build time, embed both in each target, and provide the author's GitHub link.
- CI checks first, then dual outputs. Only explicit version tags can publish; assets are separate x86 and x64 archives with SHA256 checksums.
- Verify local output and repository scope before push. Independently verify public visibility, master, and tag workflow when authenticated. Windows desktop validation is separate.
