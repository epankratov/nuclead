/* Button and ring control and WMI diagnostics for the NUC7i3BN firmware. */
#include <sys/cdefs.h>
#include "opt_acpi.h"
#include <sys/param.h>
#include <sys/systm.h>
#include <sys/kernel.h>
#include <sys/bus.h>
#include <sys/module.h>
#include <sys/sysctl.h>
#include <sys/lock.h>
#include <sys/sx.h>
#include <contrib/dev/acpica/include/acpi.h>
#include <contrib/dev/acpica/include/accommon.h>
#include <dev/acpica/acpivar.h>
#include "acpi_wmi_if.h"
#include "nucled.h"

#define NUCLED_VERSION          "0.3"
#define NUCLED_MODULE_VERSION   3
#define NUCLED_ACPI_VERSION     1
#define NUCLED_WMI_VERSION      1
#define NUCLED_CHILD_ORDER      0

ACPI_SERIAL_DECL(nucled, "NUC LED WMI");

static void
nucled_identify(driver_t *driver, device_t parent)
{
	if (acpi_disabled("nucled") ||
	    device_find_child(parent, "nucled", DEVICE_UNIT_ANY) != NULL ||
	    !ACPI_WMI_PROVIDES_GUID_STRING(parent, NUCLED_GUID))
		return;
	if (BUS_ADD_CHILD(parent, NUCLED_CHILD_ORDER, "nucled", DEVICE_UNIT_ANY) == NULL)
		device_printf(parent, "cannot add nucled child\n");
}

static int
nucled_probe(device_t dev)
{
	if (!ACPI_WMI_PROVIDES_GUID_STRING(device_get_parent(dev), NUCLED_GUID))
		return (ENXIO);
	device_set_desc(dev, "Intel NUC LED control v" NUCLED_VERSION);
	return (BUS_PROBE_DEFAULT);
}

static int
nucled_call(device_t parent, uint32_t method, uint8_t cmd[NUCLED_CMD_SIZE], char *buf,
    size_t size)
{
	ACPI_BUFFER in = { NUCLED_CMD_SIZE, cmd };
	ACPI_BUFFER out = { ACPI_ALLOCATE_BUFFER, NULL };
	ACPI_OBJECT *obj;
	ACPI_STATUS status;
	int error = EIO;

	/* WMAA is NotSerialized and shares INFO across calls. */
	ACPI_SERIAL_BEGIN(nucled);
	status = ACPI_WMI_EVALUATE_CALL(parent, NUCLED_GUID, NUCLED_INSTANCE,
	    method, &in, &out);
	obj = out.Pointer;
	if (ACPI_SUCCESS(status) && obj != NULL && out.Length >= sizeof(*obj)
	    && obj->Type == ACPI_TYPE_BUFFER) {
		if (method == NUCLED_SET)
			error = nucled_set_status(obj->Buffer.Pointer, obj->Buffer.Length);
		else
			error = nucled_format(obj->Buffer.Pointer,
			    obj->Buffer.Length, buf, size);
	}
	if (out.Pointer != NULL)
		AcpiOsFree(out.Pointer);
	ACPI_SERIAL_END(nucled);
	return (error);
}

static int
nucled_sysctl(SYSCTL_HANDLER_ARGS)
{
	device_t parent = oidp->oid_arg1;
	uint8_t cmd[NUCLED_CMD_SIZE] = { [NUCLED_ID] = (uint8_t)oidp->oid_arg2 };
	char buf[NUCLED_TEXT_SIZE] = { 0 };
	int error;

	error = nucled_call(parent, NUCLED_GET, cmd, buf, sizeof(buf));
	if (error != 0)
		return (error);
	if (req->newptr != NULL && req->newlen > NUCLED_INPUT_MAX)
		return (EINVAL);
	error = sysctl_handle_string(oidp, buf, sizeof(buf), req);
	if (error != 0 || req->newptr == NULL)
		return (error);
	error = nucled_parse(buf, req->newlen, cmd);
	if (error != 0)
		return (error);
	return (nucled_call(parent, NUCLED_SET, cmd, NULL, 0));
}

static int
nucled_attach(device_t dev)
{
	struct sysctl_ctx_list *ctx = device_get_sysctl_ctx(dev);
	struct sysctl_oid_list *tree = SYSCTL_CHILDREN(device_get_sysctl_tree(dev));

	SYSCTL_ADD_PROC(ctx, tree, OID_AUTO, "button",
	    CTLTYPE_STRING | CTLFLAG_RW | CTLFLAG_MPSAFE,
	    device_get_parent(dev), NUCLED_BUTTON, nucled_sysctl, "A",
	    "Power button LED state (write brightness,behavior,color)");
	SYSCTL_ADD_PROC(ctx, tree, OID_AUTO, "ring",
	    CTLTYPE_STRING | CTLFLAG_RW | CTLFLAG_MPSAFE,
	    device_get_parent(dev), NUCLED_RING, nucled_sysctl, "A",
	    "Front ring LED state (write brightness,behavior,color)");
	return (0);
}

static int
nucled_detach(device_t dev)
{
	return (0);
}

static device_method_t nucled_methods[] = {
	DEVMETHOD(device_identify, nucled_identify),
	DEVMETHOD(device_probe, nucled_probe),
	DEVMETHOD(device_attach, nucled_attach),
	DEVMETHOD(device_detach, nucled_detach),
	DEVMETHOD_END
};
static driver_t nucled_driver = {
	"nucled", nucled_methods, 0
};
DRIVER_MODULE(nucled, acpi_wmi, nucled_driver, 0, 0);
MODULE_DEPEND(nucled, acpi_wmi, NUCLED_WMI_VERSION,
    NUCLED_WMI_VERSION, NUCLED_WMI_VERSION);
MODULE_DEPEND(nucled, acpi, NUCLED_ACPI_VERSION,
    NUCLED_ACPI_VERSION, NUCLED_ACPI_VERSION);
MODULE_VERSION(nucled, NUCLED_MODULE_VERSION);
