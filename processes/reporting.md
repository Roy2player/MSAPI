---
name: Reporting Process
description: Describes the process of documenting and maintaining unresolved issues requiring review by the responsible Engineer.
---

# Reporting Process

`/REPORTS.md` is the centralized journal of unresolved issues requiring attention from the responsible Engineer. It is a local development workflow artifact excluded from version control through `.gitignore`.

Reports are actionable records, not general-purpose notes or a replacement for Memories.

## When to Use

Agents should report matters that:

- Expose contradictions or overlapping responsibilities in Guidelines, Processes or other repository instructions, or non-compliance with them that requires the Engineer's attention.
- Reveal significant architectural or engineering risks.
- Cannot be resolved responsibly within the Agent's autonomy.
- Require the Engineer's judgment or approval, including proposed changes to shared engineering principles or decisions affecting other Agents.

Avoid reporting routine decisions that can be responsibly made within the Agent's autonomy.

## Reporting Principles

### Relationship with Doxygen Documentation

Doxygen `@todo` entries document problems, technical debt and open questions in the documentation of the relevant source file, abstraction or function, as required by the [Doxygen Documentation Guideline](/guidelines/doxygenDocumentation.md). Reports request the responsible Engineer's attention or judgment.

Use a Report for issues without an appropriate location in Doxygen documentation, such as conflicts or overlaps between Guidelines, when they require the Engineer's attention.

When an issue requires both a `@todo` entry and a Report, record the issue in Doxygen documentation and reference the corresponding `@todo` in the Report. Provide only the additional context needed for the Engineer's review rather than duplicating the documentation.

Reporting does not replace required Doxygen documentation. Information of lasting engineering value resulting from the resolution of a Report must be documented in the relevant source documentation or Guidelines.

### Report Content

Reports should be concise, actionable and provide enough context for the Engineer to evaluate the issue. When applicable, include:

- Clear title and description.
- Relevant context, affected areas, evidence and references to relevant files.
- Why the issue requires attention, including potential consequences and risks.
- Proposed resolution or possible alternatives.
- References to related reports.

Distinguish verified facts from assumptions and hypotheses.

### Reporting Instruction Conflicts

Apply the instruction precedence defined in [AGENTS.md](/AGENTS.md).

Agents must report instruction conflicts even when the established precedence allows them to continue working.

### Report Lifecycle

Agents may add reports and update existing reports with new evidence, relevant context or references to related reports and Memories.

The presence of a report in `/REPORTS.md` indicates that the matter remains unresolved. Only the responsible Engineer may remove a report after reviewing and resolving the issue. Agents must not remove or mark reports as resolved, even after proposing or implementing a possible solution.

Agents must request clarification or approval directly from the responsible Engineer when unresolved intent or an engineering policy decision prevents them from responsibly proceeding with the affected work.

Use Reports for asynchronous review when an immediate response is not required. A Report does not replace necessary clarification or approval.

Agents should continue work that does not depend on the Engineer's decision.
