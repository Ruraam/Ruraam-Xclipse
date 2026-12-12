"""Generate C queries for the Vulkan feature structures present in this registry."""

import sys
import xml.etree.ElementTree as ET
from collections import defaultdict


def vulkan(api):
    return api is None or 'vulkan' in api.split(',')


registry = ET.parse(sys.argv[1]).getroot()
types = {node.get('name') or node.findtext('name'): node for node in registry.findall('types/type')}
extension_types = defaultdict(set)
core_types = {}


def add_required_types(owner, destination, name):
    for requirement in owner.findall('require'):
        if not vulkan(requirement.get('api')):
            continue
        for item in requirement.findall('type'):
            if not vulkan(item.get('api')):
                continue
            node = types.get(item.get('name'))
            if node is None:
                continue
            while node.get('alias'):
                node = types[node.get('alias')]
            if 'VkPhysicalDeviceFeatures2' in node.get('structextends', '').split(','):
                destination(node.get('name'), name)


for feature in registry.findall('feature'):
    if vulkan(feature.get('api')):
        add_required_types(feature, core_types.setdefault, feature.get('number'))

for extension in registry.findall('extensions/extension'):
    if ('vulkan' not in extension.get('supported', '').split(',') or extension.get('type') != 'device'
            or extension.get('platform') or extension.get('provisional') == 'true'):
        continue
    add_required_types(extension, lambda struct, name: extension_types[struct].add(name), extension.get('name'))


def members(node):
    return [member.findtext('name') for member in node.findall('member')
            if member.findtext('type') == 'VkBool32' and vulkan(member.get('api'))]


for name in members(types['VkPhysicalDeviceFeatures']):
    print(f'    FEATURE("VkPhysicalDeviceFeatures", {name}, base.features);')

for struct in sorted(set(core_types) | set(extension_types)):
    node = types[struct]
    stype = next(member.get('values') for member in node.findall('member') if member.findtext('name') == 'sType')
    conditions = []
    if struct in core_types:
        major, minor = core_types[struct].split('.')
        conditions.append(f'api >= VK_API_VERSION_{major}_{minor}')
    conditions.extend(f'has_extension(extensions, extension_count, "{name}")'
                      for name in sorted(extension_types[struct]))
    print(f'    if ({" || ".join(conditions)}) {{')
    print(f'        {struct} values = {{.sType = {stype}}};')
    print('        base.pNext = &values;')
    print('        vkGetPhysicalDeviceFeatures2(physical, &base);')
    for name in members(node):
        print(f'        FEATURE("{struct}", {name}, values);')
    print('    }')
