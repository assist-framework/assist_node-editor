# Understanding the generated block

The generator maps each child node to a uniquely named C++ member and records the headers required by its component type. Internal links become connection statements. Pins exported by the group become the public interface of the generated block, including multiplexed interfaces where present.

The right-hand component browser shows the parsed C++ types known to Assist. It exposes their module, header, source location, base classes, connectable members, supported initializers, and methods. This information helps explain why a particular node or pin can be generated and which include owns it.

Generated code captures structure, not every aspect of a running session. Review runtime parameters, external resources, scheduler assumptions, and application-specific initialization before integrating the class into a production plugin.
