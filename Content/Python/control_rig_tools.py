import contextlib

import unreal


_MAIN_GRAPH = ""
_DIRECTIONS = {
    "input": unreal.RigVMPinDirection.INPUT,
    "output": unreal.RigVMPinDirection.OUTPUT,
    "io": unreal.RigVMPinDirection.IO,
}


@unreal.ustruct()
class ControlRigPinInfo(unreal.StructBase):
    """A pin on a Control Rig node."""

    path = unreal.uproperty(str, meta=dict(ToolTip="Pin path, e.g. \"ParentConstraint.Child.Name\"."))
    direction = unreal.uproperty(str, meta=dict(ToolTip="\"input\", \"output\", \"io\", \"visible\" or \"hidden\"."))
    cpp_type = unreal.uproperty(str)
    default_value = unreal.uproperty(str, meta=dict(ToolTip="Text-exported value. Empty when the pin is linked or has none."))
    linked_to = unreal.uproperty(unreal.Array(str), meta=dict(ToolTip="Paths of the pins this pin is linked to."))


@unreal.ustruct()
class ControlRigNodeInfo(unreal.StructBase):
    """A node in a Control Rig graph."""

    name = unreal.uproperty(str)
    title = unreal.uproperty(str)
    node_type = unreal.uproperty(str, meta=dict(ToolTip="Unit struct path, function name, or node class for other nodes."))
    position = unreal.uproperty(unreal.Vector2D)
    pins = unreal.uproperty(unreal.Array(ControlRigPinInfo), meta=dict(ToolTip="Top-level pins and their sub-pins, flattened."))


@unreal.uclass()
class ControlRigTools(unreal.ToolsetDefinition):
    """Builds and edits Control Rig assets: rig functions and their arguments, unit and
    function-call nodes, pin values and links. A graph is the rig's main graph ("") or one of
    its functions, by name."""

    @unreal.ufunction(static=True, params=[str], ret=unreal.ControlRigBlueprint, meta=dict(AICallable=True))
    def create_control_rig(package_path):
        """Creates an empty Control Rig asset.

        Args:
            package_path: Package path of the new asset, e.g. "/Game/Rigs/CR_MyRig".

        Returns:
            The new rig.
        """
        if unreal.EditorAssetLibrary.does_asset_exist(package_path):
            raise ValueError(f"An asset already exists at {package_path}.")
        rig = unreal.ControlRigBlueprintFactory.create_new_control_rig_asset(package_path)
        if rig is None:
            raise RuntimeError(f"Could not create a Control Rig at {package_path}.")
        return rig

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint], ret=unreal.Array(str), meta=dict(AICallable=True))
    def list_functions(rig):
        """Returns the names of the rig's functions."""
        return [str(f.get_name()) for f in rig.get_local_function_library().get_functions()]

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, bool, bool], meta=dict(AICallable=True))
    def add_function(rig, name, mutable, public):
        """Adds a function to the rig.

        Args:
            name: Function name.
            mutable: Whether the function has an execution pin.
            public: Whether other rigs can call it.
        """
        library = rig.get_local_function_library()
        if library.find_function(name) is not None:
            raise ValueError(f"The rig already has a function named {name}.")
        with ControlRigTools._editing(rig):
            controller = rig.get_controller(library)
            if controller.add_function_to_library(name, mutable) is None:
                raise RuntimeError(f"Could not add function {name}.")
            if public:
                controller.mark_function_as_public(name, True)

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str], meta=dict(AICallable=True))
    def remove_function(rig, name):
        """Removes a function from the rig."""
        library = rig.get_local_function_library()
        ControlRigTools._function(rig, name)
        with ControlRigTools._editing(rig):
            removed = rig.get_controller(library).remove_function_from_library(name)
        if not removed:
            raise RuntimeError(f"Could not remove function {name}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, str, str, str, str], ret=str, meta=dict(AICallable=True))
    def add_function_pin(rig, function, pin_name, direction, cpp_type, cpp_type_object_path, default_value):
        """Adds an argument to a function.

        Args:
            pin_name: Argument name.
            direction: "input", "output" or "io".
            cpp_type: C++ type, e.g. "bool", "float", "FTransform", "FRigElementKey".
            cpp_type_object_path: Path of the struct or enum, e.g. "/Script/CoreUObject.Transform". Empty for plain types.
            default_value: Text-exported default. Empty for the type's default.

        Returns:
            The argument's name as created.
        """
        if direction not in _DIRECTIONS:
            raise ValueError(f"direction must be one of {sorted(_DIRECTIONS)}, not {direction!r}.")
        with ControlRigTools._editing(rig):
            added = ControlRigTools._controller(rig, function).add_exposed_pin(pin_name, _DIRECTIONS[direction], cpp_type, cpp_type_object_path, default_value)
        if not added or str(added) == "None":
            raise RuntimeError(f"Could not add pin {pin_name} of type {cpp_type} to {function}.")
        return str(added)

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str], meta=dict(AICallable=True))
    def remove_function_pin(rig, function, pin_name):
        """Removes an argument from a function."""
        with ControlRigTools._editing(rig):
            removed = ControlRigTools._controller(rig, function).remove_exposed_pin(pin_name)
        if not removed:
            raise RuntimeError(f"{function} has no argument {pin_name}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, unreal.Vector2D, str], ret=str, meta=dict(AICallable=True))
    def add_unit_node(rig, graph, struct_path, position, node_name):
        """Adds a rig unit node, e.g. "/Script/ControlRig.RigUnit_ParentConstraint".

        Args:
            node_name: Requested name. Empty to let the graph pick one.

        Returns:
            The node's name.
        """
        with ControlRigTools._editing(rig):
            node = ControlRigTools._controller(rig, graph).add_unit_node_from_struct_path(struct_path, "Execute", position, node_name)
        if node is None:
            raise RuntimeError(f"Could not add a {struct_path} node to graph {graph!r}.")
        return str(node.get_name())

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, unreal.Vector2D, str], ret=str, meta=dict(AICallable=True))
    def add_template_node(rig, graph, notation, position, node_name):
        """Adds a template node by its notation, e.g. "DISPATCH_RigVMDispatch_If(in Condition,in True,in False,out Result)".

        Args:
            node_name: Requested name. Empty to let the graph pick one.

        Returns:
            The node's name.
        """
        with ControlRigTools._editing(rig):
            node = ControlRigTools._controller(rig, graph).add_template_node(notation, position, node_name)
        if node is None:
            raise RuntimeError(f"Could not add template node {notation} to graph {graph!r}.")
        return str(node.get_name())

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, unreal.ControlRigBlueprint, str, unreal.Vector2D, str], ret=str, meta=dict(AICallable=True))
    def add_function_call_node(rig, graph, function_rig, function, position, node_name):
        """Adds a node that calls a function of this rig or of another rig.

        Args:
            function_rig: The rig that owns the function. Another rig's function must be public.
            node_name: Requested name. Empty to let the graph pick one.

        Returns:
            The node's name.
        """
        definition = ControlRigTools._function(function_rig, function)
        with ControlRigTools._editing(rig):
            controller = ControlRigTools._controller(rig, graph)
            if function_rig == rig:
                node = controller.add_function_reference_node(definition, position, node_name)
            else:
                node = controller.add_external_function_reference_node(function_rig.get_path_name(), function, position, node_name)
        if node is None:
            raise RuntimeError(f"Could not add a call to {function} to graph {graph!r}.")
        return str(node.get_name())

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str], meta=dict(AICallable=True))
    def remove_node(rig, graph, node_name):
        """Removes a node and its links."""
        with ControlRigTools._editing(rig):
            removed = ControlRigTools._controller(rig, graph).remove_node_by_name(node_name)
        if not removed:
            raise RuntimeError(f"Graph {graph!r} has no node {node_name}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, str], meta=dict(AICallable=True))
    def set_pin_value(rig, graph, pin_path, value):
        """Sets a pin's value.

        Args:
            pin_path: e.g. "Node.Weight" or "Node.Child.Name".
            value: Text-exported value, e.g. "0.5", "True", "(X=1.0,Y=0.0,Z=0.0)".
        """
        controller = ControlRigTools._controller(rig, graph)
        ControlRigTools._pin(controller, pin_path)
        with ControlRigTools._editing(rig):
            changed = controller.set_pin_default_value(pin_path, value, True)
        if not changed:
            raise RuntimeError(f"Could not set {pin_path} to {value!r}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, str], meta=dict(AICallable=True))
    def add_link(rig, graph, source_pin, target_pin):
        """Links an output pin to an input pin."""
        controller = ControlRigTools._controller(rig, graph)
        ControlRigTools._pin(controller, source_pin)
        ControlRigTools._pin(controller, target_pin)
        with ControlRigTools._editing(rig):
            linked = controller.add_link(source_pin, target_pin)
        if not linked:
            raise RuntimeError(f"Could not link {source_pin} to {target_pin}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str, str, str], meta=dict(AICallable=True))
    def remove_link(rig, graph, source_pin, target_pin):
        """Removes the link from an output pin to an input pin."""
        with ControlRigTools._editing(rig):
            broken = ControlRigTools._controller(rig, graph).break_link(source_pin, target_pin)
        if not broken:
            raise RuntimeError(f"There is no link from {source_pin} to {target_pin}.")

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint, str], ret=unreal.Array(ControlRigNodeInfo), meta=dict(AICallable=True))
    def get_graph(rig, graph):
        """Returns every node in a graph with its pins, values and links."""
        nodes = []
        for node in ControlRigTools._controller(rig, graph).get_graph().get_nodes():
            info = ControlRigNodeInfo()
            info.name = str(node.get_name())
            info.title = str(node.get_node_title())
            info.node_type = ControlRigTools._node_type(node)
            info.position = node.get_position()
            pins = []
            for pin in node.get_all_pins_recursively():
                pin_info = ControlRigPinInfo()
                pin_info.path = str(pin.get_pin_path())
                pin_info.direction = pin.get_direction().name.lower()
                pin_info.cpp_type = str(pin.get_cpp_type())
                pin_info.default_value = str(pin.get_default_value())
                pin_info.linked_to = [str(p.get_pin_path()) for p in list(pin.get_linked_target_pins()) + list(pin.get_linked_source_pins())]
                pins.append(pin_info)
            info.pins = pins
            nodes.append(info)
        return nodes

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint], meta=dict(AICallable=True))
    def compile_rig(rig):
        """Compiles the rig. Compile errors are listed in the editor's Compiler Results; this
        engine does not report them to tools."""
        try:
            unreal.BlueprintEditorLibrary.compile_blueprint(rig)
        except RuntimeError as error:
            raise RuntimeError(f"{rig.get_path_name()} failed to compile: {error}") from None
        rig.recompile_vm()

    @unreal.ufunction(static=True, params=[unreal.ControlRigBlueprint], meta=dict(AICallable=True))
    def save_rig(rig):
        """Saves the rig's package."""
        if not unreal.EditorAssetLibrary.save_loaded_asset(rig, False):
            raise RuntimeError(f"Could not save {rig.get_path_name()}.")

    @staticmethod
    @contextlib.contextmanager
    def _editing(rig):
        # The VM recompiles after every edit by default, and a half-built graph reports errors
        # for each one. Compiling is left to compile_rig.
        was = rig.get_auto_vm_recompile()
        rig.set_auto_vm_recompile(False)
        try:
            yield
        finally:
            rig.set_auto_vm_recompile(was)

    @staticmethod
    def _function(rig, name):
        definition = rig.get_local_function_library().find_function(name)
        if definition is None:
            raise ValueError(f"{rig.get_path_name()} has no function named {name}.")
        return definition

    @staticmethod
    def _controller(rig, graph):
        if graph == _MAIN_GRAPH:
            return rig.get_controller_by_name("RigVMModel")
        return rig.get_or_create_controller(ControlRigTools._function(rig, graph).get_contained_graph())

    @staticmethod
    def _pin(controller, pin_path):
        pin = controller.get_graph().find_pin(pin_path)
        if pin is None:
            raise ValueError(f"Graph {controller.get_graph().get_graph_name()!r} has no pin {pin_path}.")
        return pin

    @staticmethod
    def _node_type(node):
        if isinstance(node, unreal.RigVMUnitNode):
            struct = node.get_script_struct()
            return struct.get_path_name() if struct else "RigVMUnitNode"
        if isinstance(node, unreal.RigVMFunctionReferenceNode):
            return f"function {node.get_referenced_function_header().get_editor_property('name')}" if hasattr(node, "get_referenced_function_header") else "RigVMFunctionReferenceNode"
        return node.get_class().get_name()


def register():
    unreal.ToolsetRegistry.register_toolset_class(ControlRigTools)


def unregister():
    unreal.ToolsetRegistry.unregister_toolset_class(ControlRigTools)
