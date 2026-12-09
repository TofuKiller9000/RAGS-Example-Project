import unreal
import os
import copy
import sys
import json

def AddOrUpdateDT(s_name, s_data, path):

	data_table = unreal.load_asset(path)
	if not data_table:
		unreal.log_error("Could not load Radio Data table")
		return False
	unreal.log_warning("Station name: " + str(s_name))
	unreal.log_warning("Station data type: " + str(type(s_data)))

    
	row_struct = data_table.get_editor_property("row_struct")
	json_string = unreal.DataTableFunctionLibrary.export_data_table_to_json_string(data_table)

	if not json_string: 
		unreal.log_error("Could not export data table")
		return False
	else:
		print("Success exporting data table from function library")

	rows = json.loads(json_string)

	found = False

	for index, row in enumerate(rows):
		if row.get("Name") == s_name:
			rows[index] = {
				"Name": s_name, 
				**s_data
			}
			found = True
			break

	if not found: 
		rows.append({"Name": s_name, **s_data})


	updated_json = json.dumps(rows)

	success = unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(data_table, updated_json, row_struct)

	if not success:
		unreal.log_error("Failed to import updated data table")
		return False

	unreal.EditorAssetLibrary.save_loaded_asset(data_table)

	unreal.log("Successfully updated station: " + s_name)

data = AddOrUpdateDT(station_name, station_data, dt_path)

