# Kernel source releases

1. Record the exact source revisions, configuration and module selection used
   for the ROM. Preserve the completed build's source-state records and artifacts.
2. Import those source trees and required build changes into this repository.
   Update the original authored patch series and pin every external dependency.
   Keep new development out of an already published source tag.
3. Check source trees, licences, source gaps and private-data exclusions. Keep
   upstream authorship and notices. Resolve missing corresponding source before
   claiming complete source coverage.
4. Commit related changes by subsystem or release integration. Create an
   annotated `crdroid-<version>-<date>` tag at the corresponding source commit.
   Use a distinct suffix when more than one kernel is released on the same day.
5. Run `tools/verify_sources.py` from that tag. After compilation,
   `tools/record_rom.py --rom ROM.zip --kernel-out OUT --out RECORD.json`
   checks that the actual boot kernel matches a completed build attestation.
   Review module identities and retain this post-build attestation alongside the
   ROM. Keep the immutable source tag unchanged; record historical ROM mappings
   under `releases/<tag>/` when preparing the source snapshot.
6. Review the final source diff, tags, dependencies and remaining source gaps
   before a public push. Publish only explicit reviewed refs by fast-forward;
   never retag an existing release or force-push its history. Link the exact tag
   from the ROM release announcement.

The historical 29 and 30 December records were reconstructed from their existing
ROM images, source pins and build artifacts. No reproduction build was performed
during that preparation. Future releases should record inputs at build time.

Device, application, vendor userspace and private deployment repositories are
outside this source repository unless their contents are required corresponding
source or build scripts for the distributed kernel or modules. Visibility alone
does not determine the licence obligation.
