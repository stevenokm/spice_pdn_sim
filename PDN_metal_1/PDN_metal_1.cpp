//PDN_metal_1.cpp
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>
#include <list>
using namespace std;

typedef struct
{
	char name[ 1000 ];
	
	float llx;
	float lly;
	float urx;
	float ury;
	double current;
	
	float x;
	float power_y;
	float ground_y;
} cell_list;
typedef struct
{
	char name[ 1000 ];
	
	float x;
	float power_y;
	float ground_y;
} scell_list;
typedef struct
{
	char via_layer[ 1000 ];

	float x;
	float y;
} via_list;
typedef struct
{
	float x;
	float y;
} svia_list;

float block_llx, block_lly, block_urx, block_ury;
float pre_block_llx, pre_block_lly, pre_block_urx, pre_block_ury;
bool PG_pattern;	// True->PGP / False->GPG
int counter = 0;
int cell_counter = 1;
int via_counter = 1;
int via2_counter = 1;
int via3_counter = 1;
int via4_counter = 1;
int via5_counter = 1;
list<scell_list> pre_scell_low;
list<scell_list> pre_scell_high;
list<svia_list> pre_svia_low;
list<svia_list> pre_svia_high;

int pcount = 1; 		// Testcase01 debug
int gcount = 1;

bool compare_viax( const via_list &first, const via_list &second )
{
	return first.x < second.x;
}
bool compare_sviax( const svia_list &first, const svia_list &second )
{
	return first.x < second.x;
}
bool compare_cellx( const cell_list &first, const cell_list &second )
{
	return first.x < second.x;
}
bool compare_scellx( const scell_list &first, const scell_list &second )
{
	return first.x < second.x;
}
//bool compare_viay( const via_list &first, const via_list &second )
//{
//	return first.y < second.y;
//}
bool compare_viay_x( const via_list &first, const via_list &second )
{
	if( first.y == second.y )
		return compare_viax(first, second);
	else 
	 	return first.y < second.y;
}
bool redundant_via( const via_list &first, const via_list &second )
{
	return ( first.x == second.x && first.y == second.y );
}
bool same_svia_location( const svia_list &first, const svia_list &second )
{
	return ( first.x == second.x && first.y == second.y );
}

void Build( float [] , list<cell_list>& , list<via_list>&  );
void Remove_redundant( list<via_list>& );
void Generate_follow_pin( list<via_list>& , list<via_list>& , list<via_list>& , 
							list<via_list>& , list<via_list>&  );
void Generate_point_low( list<scell_list>& , list<svia_list>&  );
void Generate_point_low_previous( list<scell_list>& , list<svia_list>&  );
void Generate_point_middle( float , list<cell_list>& , list<svia_list>&  );
void Generate_point_high( list<scell_list>& , list<svia_list>&  );
void Generate_point_high_previous( list<scell_list>& , list<svia_list>&  );
int begintype( float , float , float  ); 
void Generate_measurement_power( list<cell_list>&  );
void Generate_measurement_ground( list<cell_list>&  );
void Generate_cell_voltage_drop( list<cell_list>&  );
void Generate_measurement_cell( list<cell_list>&  );

int main(int argc, char * argv[] )
{
	if( argc < 2 )	// No input file
	{	
		cout << "Error! Input the file" << endl;
		exit( 0 );
	}

	bool full = false;	// Check if every "Y" candidate exist
	float select_pg[ 4 ] = { 0, -1, -1, -1 };	
	float modify_x = 0;
	int cell_info_counter = -1;
	int block_info_counter = -1;
	char buff[ 1000 ];
	char* tokptr = NULL;
	int multiblock = 0;

	ifstream inFile( argv[1] );
	// Create cell list
	list<cell_list> cell;
	// Create via list
	list<via_list> via;
	list<via_list> via1;
	list<via_list> via2;
	list<via_list> via3;
	list<via_list> via4;
	list<via_list> via5;

	while( !inFile.eof() )
	{
		inFile.getline( buff, 10000 );
		tokptr = strtok( buff, ".\\\n' " );

		if( tokptr == NULL )
			continue;
		
		if( strcmp( tokptr, "row_block" ) == 0 )
		{
			multiblock++;
			if( multiblock > 1 )
			{
				// Missing cell or via debug
				if( select_pg[ 1 ] == select_pg[ 3 ] )
					cout << "* Block error PG[1]=[3]" << endl;
				if( full == false )
					cout << "* Block missing PG[2]" << endl;
				
				Build( select_pg, cell, via );
				multiblock--;
				
				full = false;
				// Recreate cell list
				cell.clear();
				// Recreate via list
				via.clear();
			}
			
			block_info_counter = -1;
			tokptr = strtok( NULL, "{ } " );
			
			while( tokptr != NULL )
			{
				block_info_counter++;
				fixed;
				setprecision(3);
				if( block_info_counter == 0 )		// Get block llx
				{
					pre_block_llx = block_llx;
					block_llx = atof( tokptr );
				}
				else if( block_info_counter == 1 )	// Get block lly
				{
					pre_block_lly = block_lly;
					block_lly = atof( tokptr );
				}
				else if( block_info_counter == 2 )	// Get block urx
				{
					pre_block_urx = block_urx;
					block_urx = atof( tokptr );
				}
				else if( block_info_counter == 3 )	// Get block ury
				{
					pre_block_ury = block_ury;
					block_ury = atof( tokptr );
				}
				else
					cout << "Undefined block information" << endl;

				// Record "Y" positions
				select_pg[ 1 ] = block_lly;
				select_pg[ 3 ] = block_ury;

				tokptr = strtok( NULL, "{ } " );
			}
		}
		else if( strcmp( tokptr, "pg_pattern" ) == 0 )
		{
			tokptr = strtok( NULL, " \n\r" );
			// Get PG pattern
			if( strcmp( tokptr, "PGP" ) == 0 )
				PG_pattern = true;
			else if( strcmp( tokptr, "GPG" ) == 0 )
				PG_pattern = false;
			else
				cout << "Undefined PG pattern" << endl;
		}
		else if( strcmp( tokptr, "cell" ) == 0 )
		{
			cell_list newcell;
			cell_info_counter = -1;
			tokptr = strtok( NULL, "{ } " );
			
			// Get cell information
			while( tokptr != NULL )
			{
				cell_info_counter++;
				if( cell_info_counter == 0 )		// Get cell name
					strcpy( newcell.name, tokptr );
				else if( cell_info_counter == 1 )	// Get cell llx
					newcell.llx = atof( tokptr );
				else if( cell_info_counter == 2 )	// Get cell lly
					newcell.lly = atof( tokptr );
				else if( cell_info_counter == 3 )	// Get cell urx
				{
					newcell.urx = atof( tokptr );
					
					// Calculate cell "X" position
					newcell.x = ( newcell.llx + newcell.urx ) / 2;
				}
				else if( cell_info_counter == 4 )	// Get cell ury
				{
					newcell.ury = atof( tokptr );
					
					// Record "Y" position
					if( full == false )
					{
						if( newcell.lly == select_pg[ 1 ] )
						{
							select_pg[ 2 ] = newcell.ury;
							full = true;
						}
						else if( newcell.ury == select_pg[ 3 ] )
						{
							select_pg[ 2 ] = newcell.lly;
							full = true;
						}
					}
				}
				else if( cell_info_counter == 5 )	// Get cell current and after modify PUSH BACK to list 
				{
					newcell.current = atof( tokptr );

					// Check and modify cell information
					if( newcell.llx < block_llx )
					{
						strncat( newcell.name, "_R", 2 );
						modify_x = newcell.llx;
						newcell.llx = block_llx;
						// Recalculate cell "X" position
						newcell.x = ( newcell.llx + newcell.urx ) / 2;
						// Recalculate cell current
						newcell.current *= ( ( newcell.urx - newcell.llx ) / ( newcell.urx - modify_x ) );
					}
					else if( newcell.urx > block_urx )
					{
						strncat( newcell.name, "_L", 2 );
						modify_x = newcell.urx;
						newcell.urx = block_urx;
						// Recalculate cell "X" position
						newcell.x = ( newcell.llx + newcell.urx ) / 2;
						// Recalculate cell current
						newcell.current *= ( ( newcell.urx - newcell.llx ) / ( modify_x - newcell.llx ) );
					}

					// Push back
					cell.push_back( newcell );
				}
				else
					cout << "Undefined cell information" << endl;
				

				tokptr = strtok( NULL, "{ } " );
			}
		}
		else if( strcmp( tokptr, "via" ) == 0 )
		{
			tokptr = strtok( NULL, "{ }\\\n\r' " );
			// Get the location of vias in current block
			via_list newvia;

			newvia.x = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r' " );
			newvia.y = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r' " );
			strcpy( newvia.via_layer, tokptr );

			// Record "Y"
			if( strcmp( newvia.via_layer, "VIA1" ) == 0 )
				if( full == false )
					if( newvia.y != select_pg[ 1 ] && newvia.y != select_pg[ 3 ] )
					{
						select_pg[ 2 ] = newvia.y;
						full = true;
					}
			// PUSH BACK to list
			if( strcmp( newvia.via_layer, "VIA1" ) == 0 )
			{
				via.push_back( newvia );
				via1.push_back( newvia );
			}
			if( strcmp( newvia.via_layer, "VIA2" ) == 0 )
				via2.push_back( newvia );
			if( strcmp( newvia.via_layer, "VIA3" ) == 0 )
				via3.push_back( newvia );
			if( strcmp( newvia.via_layer, "VIA4" ) == 0 )
				via4.push_back( newvia );
			if( strcmp( newvia.via_layer, "VIA5" ) == 0 )
				via5.push_back( newvia );
		}
	}
	inFile. close();

	// Missing cell or via debug
	if( select_pg[ 1 ] == select_pg[ 3 ] )
		cout << "* Block error PG[1]=[3]" << endl;
	if( full == false )
		cout << "* Block missing PG[2]" << endl;

	// Build last block
	if( multiblock == 1 )
		Build( select_pg, cell, via );

	// Double check unGenerated cell row
	if( !pre_scell_low.empty() )
	{
		cout << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
		Generate_point_low( pre_scell_low, pre_svia_low );
		pre_scell_low.clear();
		pre_svia_low.clear();
	}
	if( !pre_scell_high.empty() )
	{
		cout << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
		Generate_point_high( pre_scell_high, pre_svia_high );
		pre_scell_high.clear();
		pre_svia_high.clear();
	}
	
	// Output via list to present follow pins
	Remove_redundant( via1 );
	Remove_redundant( via2 );
	Remove_redundant( via3 );
	Remove_redundant( via4 );
	Remove_redundant( via5 );
	Generate_follow_pin( via1, via2, via3, via4, via5 );
	
	// Free
	cell.clear();
	
	via.clear();
	via1.clear();
	via2.clear();
	via3.clear();
	via4.clear();
	via5.clear();
	
	pre_scell_low.clear();
	pre_scell_high.clear();

	return 0;
}

void Build( float select_pg[ 4 ], list<cell_list>& cell, list<via_list>& via )
{
	// Sort via list by "X" position 
	via.sort( compare_viax );		
	// Sort cell list by "X" position
	cell.sort( compare_cellx );
	// Determine P/G "Y" position on all cells
	list<cell_list>::iterator cit = cell.begin();
	while( cit != cell.end() )
	{
		if( cit->lly == select_pg[ 2 ] )
		{
			if( PG_pattern == true )
			{
				cit->power_y = cit->ury;
				cit->ground_y = cit->lly;
			}
			else
			{
				cit->power_y = cit->lly;
				cit->ground_y = cit->ury;
			}
		}
		else if( cit->ury == select_pg[ 2 ] )
		{
			if( PG_pattern == true )
			{
				cit->power_y = cit->lly;
				cit->ground_y = cit->ury;
			}
			else
			{
				cit->power_y = cit->ury;
				cit->ground_y = cit->lly;
			}
		}
		else
		{
			cout << "Unexpected PG results" << endl;
			cout << cit->lly << " " << cit->ury << endl;
		}

		cit++;
	}
	
	// Create scell list
	list<scell_list> scell_low;
	list<scell_list> scell_high;
	
	// Create two cell lists to present two rows
	cit = cell.begin();
	while( cit != cell.end() )
	{
		scell_list newscell;
		strcpy( newscell.name, cit->name );
		newscell.x = cit->x;
		newscell.power_y = cit->power_y;
		newscell.ground_y = cit->ground_y;

		if( cit->lly == select_pg[ 1 ] ) 		// Low row
			scell_low.push_back( newscell );
		else if( cit->ury == select_pg[ 3 ] )	// High row
			scell_high.push_back( newscell );
		else
			cout << "Unexpected cell row" << endl;

		cit++;
	}

	// Create svia list
	list<svia_list> svia_low;
	list<svia_list> svia_middle;
	list<svia_list> svia_high;

	// Create via lists to present three rows 
	list<via_list>::iterator vit = via.begin();
	while( vit != via.end() )
	{
		svia_list newsvia;
		newsvia.x = vit->x;
		newsvia.y = vit->y;

		if( vit->y == select_pg[ 1 ] )
			svia_low.push_back( newsvia );
		else if( vit->y == select_pg[ 2 ] )
			svia_middle.push_back( newsvia );
		else if( vit->y == select_pg[ 3 ] )
			svia_high.push_back( newsvia );	

		vit++;
	}

	// Repeated VIA1 records must not create zero-length self-resistors.
	svia_low.sort( compare_sviax );
	svia_low.unique( same_svia_location );
	svia_middle.sort( compare_sviax );
	svia_middle.unique( same_svia_location );
	svia_high.sort( compare_sviax );
	svia_high.unique( same_svia_location );
 	
	// Generate connection points
	Generate_point_middle( select_pg[ 2 ], cell, svia_middle );
	
	// Deal with the cell row same as other block merge information
	if( block_lly == pre_block_ury ) 		// New block is "ON" the previous block
	{
		if( !pre_scell_low.empty() || !pre_svia_low.empty() )
		{
			cout << "* ON Block " << pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
			Generate_point_low_previous( pre_scell_low, pre_svia_low );
			pre_scell_low.clear();
			pre_svia_low.clear();
		}
	
		if( !pre_scell_high.empty() || !pre_svia_high.empty() )
		{
			cout << "* ON Block merge " << pre_block_lly << " " << block_lly << endl;
			scell_low.insert( scell_low.end(), pre_scell_high.begin(), pre_scell_high.end() );
			scell_low.sort( compare_scellx );
			svia_low.insert( svia_low.end(), pre_svia_high.begin(), pre_svia_high.end() );
			svia_low.sort( compare_sviax );
			svia_low.unique( same_svia_location );
			Generate_point_low( scell_low, svia_low );
			pre_scell_high.clear();
			pre_svia_high.clear();

			pre_scell_high.assign( scell_high.begin(), scell_high.end() );
			pre_svia_high.assign( svia_high.begin(), svia_high.end() );
		}
	}
	else if( block_ury == pre_block_lly )	// New block is "UNDER" the previous block
	{
		if( !pre_scell_high.empty() || !pre_svia_high.empty() )
		{
			cout << "* UNDER Block " << pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
			Generate_point_high_previous( pre_scell_high, pre_svia_high );
			pre_scell_high.clear();
			pre_svia_high.clear();
		}
	
		if( !pre_scell_low.empty() || !pre_svia_low.empty() )
		{
			cout << "* UNDER Block merge " << pre_block_ury << " " << block_ury << endl;
			scell_high.insert( scell_high.end(), pre_scell_low.begin(), pre_scell_low.end() );
			scell_high.sort( compare_scellx );
			svia_high.insert( svia_high.end(), pre_svia_low.begin(), pre_svia_low.end() );
			svia_high.sort( compare_sviax );
			svia_high.unique( same_svia_location );
			Generate_point_high( scell_high, svia_high );
			pre_scell_low.clear();
			pre_svia_low.clear();

			pre_scell_low.assign( scell_low.begin(), scell_low.end() );
			pre_svia_low.assign( svia_low.begin(), svia_low.end() );
		}
	}
	else
	{
		if( !pre_scell_low.empty() || !pre_svia_low.empty() )
		{
			cout << "* Left Block " << pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
			Generate_point_low_previous( pre_scell_low, pre_svia_low );
			pre_scell_low.clear();
			pre_svia_low.clear();
		}
		if( !pre_scell_high.empty() || !pre_svia_high.empty() )
		{
			cout << "* Left Block " << pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
			Generate_point_high_previous( pre_scell_high, pre_svia_high );
			pre_scell_high.clear();
			pre_svia_high.clear();
		}
		
		pre_scell_low.assign( scell_low.begin(), scell_low.end() );
		pre_scell_high.assign( scell_high.begin(), scell_high.end() );
		pre_svia_low.assign( svia_low.begin(), svia_low.end() );
		pre_svia_high.assign( svia_high.begin(), svia_high.end() );
	}

	// Generate cell current for voltage drop
	Generate_cell_voltage_drop( cell );
	// Measurement Functions
	// Power VDD
	Generate_measurement_power( cell );
	// Ground GND
	Generate_measurement_ground( cell );
	// Cell voltage drop
	Generate_measurement_cell( cell );

	// Free memory space
	scell_low.clear();
	scell_high.clear();
	svia_low.clear();
	svia_middle.clear();
	svia_high.clear();
}

void Remove_redundant( list<via_list>& via )
{
//	via.sort( compare_viay );
	via.sort( compare_viay_x );
	via.unique( redundant_via );

//	for( list<via_list>::iterator vit1=via.begin(); vit1!=via.end(); vit1++ )
//		for( list<via_list>::iterator vit2=via.begin(); vit2!=via.end(); vit2++ )
//			if( vit1!=vit2 && vit1->x == vit2->x && vit1->y == vit2->y )
//			{
//				vit2 = via.erase( vit2 );
//				vit2--;
//			}
}

void Generate_follow_pin( list<via_list>& via, list<via_list>& via2, list<via_list>& via3, 
							list<via_list>& via4, list<via_list>& via5 )
{
	ofstream outFile( "VIA_connection.sp", ios::out | ios::app );
	
	list<via_list>::iterator vit = via.begin();
	outFile << "* VIA1 connection" << endl;
	while( vit != via.end() )
	{
		outFile << "Rv1_" << via_counter << "\t" 
				<< "Nv1_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv2_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "'R_VIA1'" << endl; 
		
		via_counter++;
		vit++;
	}

	vit = via2.begin();
	outFile << "* VIA2 connection" << endl;
	while( vit != via2.end() )
	{
		outFile << "Rv2_" << via2_counter << "\t" 
				<< "Nv2_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv3_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "'R_VIA2'" << endl; 
		
		via2_counter++;
		vit++;
	}
	
	vit = via3.begin();
	outFile << "* VIA3 connection" << endl;
	while( vit != via3.end() )
	{
		outFile << "Rv3_" << via3_counter << "\t" 
				<< "Nv3_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv4_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "'R_VIA3'" << endl; 
		
		via3_counter++;
		vit++;
	}

	vit = via4.begin();
	outFile << "* VIA4 connection" << endl;
	while( vit != via4.end() )
	{
		outFile << "Rv4_" << via4_counter << "\t" 
				<< "Nv4_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv5_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "'R_VIA4'" << endl; 
		
		via4_counter++;
		vit++;
	}
	
	vit = via5.begin();
	outFile << "* VIA5 connection" << endl;
	while( vit != via5.end() )
	{
		outFile << "Rv5_" << via5_counter << "\t" 
				<< "Nv5_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv6_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "'R_VIA5'" << endl; 
		
		via5_counter++;
		vit++;
	}

	outFile.close();
}

void Generate_point_low( list<scell_list>& scell_low, list<svia_list>& svia_low )
{
	cout << "* Wire Low" << endl;

	float scellx = 0;
	if( scell_low.empty() )
		scellx = -1;
	else
		scellx = scell_low.begin()->x;
	float sviax = 0;
	if( svia_low.empty() )
		sviax = -1;
	else
		sviax = svia_low.begin()->x;

	// Signal for begin point for a dummy point on the metal row
	bool bflag = false;
	float currentX = 0;
	int type = begintype( block_llx, scellx, sviax );
	if( type == 1 )			// block
		currentX = block_llx;
	else if( type == 2 )	// cell
		currentX = scellx;
	else if( type == 3 )	// via
		currentX = sviax;
	else
		cout << "Undefined begin type" << endl;
	
	list<scell_list>::iterator scit = scell_low.begin();
	list<svia_list>::iterator svit = svia_low.begin();
	// Testcase debug "Voltage input points for taking away high_level PDN"
	ofstream outFile( "Input.sp", ios::out | ios::app );
	outFile << "* low / Block " << fixed << setprecision(3) 
			<< block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
	for( list<svia_list>::iterator it=svia_low.begin(); it!=svia_low.end(); it++ )
	{
		if( PG_pattern == true )
		{
			outFile << "Rp_input" << pcount << "\tinput\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			pcount++;
		}
		else
		{
			outFile << "Rg_input" << gcount << "\tGND\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			gcount++;
		}
	}
	outFile.close();
	
	while( currentX != block_urx )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( currentX == block_llx && bflag == false )
		{
			bflag = true;
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";

			if( scit != scell_low.end() && svit != svia_low.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_low.end() )		
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
		}
		else if( scit != scell_low.end() && currentX == scit->x ) 			// A row with cell
		{
			if( PG_pattern == true )
				cout << "N" << scit->name << "\t\t";
			else
				cout << "Ng" << scit->name << "\t\t";

			// Move to next cell
			if( scit != scell_low.end() )
				scit++;

			if( scit == scell_low.end() )				// After move to next. If cell list become NULL
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3)<< ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )								// With no via left
			{
				// Only compare cell and block limit
				if( scit->x <= block_urx )
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( svit != svia_low.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via 
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( svit != svia_low.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else
				cout << "List error in cell" << endl;
		}
		else if( svit != svia_low.end() && currentX == svit->x )			// A row with via
		{ 
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			
			// Move to next via
			if( svit != svia_low.end() )
				svit++;

			if( svit == svia_low.end() )					// After move to next. If via list become NULL
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else if( scit == scell_low.end() )				// With no cell left
			{
				if( svit->x <= block_urx )
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( scit != scell_low.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else 
			{
				cout << "List error in via low" << endl;
				cout << "currentX: " << fixed << setprecision(3) << currentX << endl 
						<< "via: " << fixed << setprecision(3) << svit->x << " / " << svit->y << endl 
						<< "cell: " << scit->name << " " << fixed << setprecision(3) << scit->x << endl;
				exit(1);
			}
		}
		else if( scit == scell_low.end() || svit == svia_low.end() ||
				( currentX == block_llx && currentX != scit->x && currentX != svit->x ) )	// No cell and via
		{
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";

			if( scit != scell_low.end() && svit != svia_low.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_low.end() )		
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else
				cout << "List error low" << endl;
		}
		else
			cout << "Error currentX" << endl;
	}

	// Check dummy point at the end of a metal row
	if( block_urx == scit->x || block_urx == svit->x )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( block_urx == scit->x )
		{
			if( PG_pattern == true )
			{
				cout << "N" << scit->name << "\t\t";
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			}
			else
			{
				cout << "Ng" << scit->name << "\t\t";
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			}
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else if( block_urx == svit->x )
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else
			cout << "Missing end dummy point" << endl;
	}
}

void Generate_point_low_previous( list<scell_list>& scell_low, list<svia_list>& svia_low )
{
	cout << "* Wire Low" << endl;

	float scellx = 0;
	if( scell_low.empty() )
		scellx = -1;
	else
		scellx = scell_low.begin()->x;
	float sviax = 0;
	if( svia_low.empty() )
		sviax = -1;
	else
		sviax = svia_low.begin()->x;

	// Signal for begin point for a dummy point on the metal row
	bool bflag = false;
	float currentX = 0;
	int type = begintype( pre_block_llx, scellx, sviax );
	if( type == 1 )			// pre_block
		currentX = pre_block_llx;
	else if( type == 2 )	// cell
		currentX = scellx;
	else if( type == 3 )	// via
		currentX = sviax;
	else
		cout << "Undefined begin type" << endl;
	
	list<scell_list>::iterator scit = scell_low.begin();
	list<svia_list>::iterator svit = svia_low.begin();
	// Testcase debug "Voltage input points for taking away high_level PDN"
	ofstream outFile( "Input.sp", ios::out | ios::app );
	outFile << "* Pre_block low / Block " << fixed << setprecision(3) 
			<< pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
	for( list<svia_list>::iterator it=svia_low.begin(); it!=svia_low.end(); it++ )
	{
		if( PG_pattern == true )
		{
			outFile << "Rp_input" << pcount << "\tinput\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			pcount++;
		}
		else
		{
			outFile << "Rg_input" << gcount << "\tGND\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			gcount++;
		}
	}
	outFile.close();
	
	while( currentX != pre_block_urx )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( currentX == block_llx && bflag == false )
		{
			bflag = true;
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_lly )*1000 << "\t\t";

			if( scit != scell_low.end() && svit != svia_low.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_low.end() )		
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
		}
		else if( scit != scell_low.end() && currentX == scit->x ) 			// A row with cell
		{
			if( PG_pattern == true )
				cout << "N" << scit->name << "\t\t";
			else
				cout << "Ng" << scit->name << "\t\t";

			// Move to next cell
			if( scit != scell_low.end() )
				scit++;

			if( scit == scell_low.end() )				// After move to next. If cell list become NULL
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3)<< ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )								// With no via left
			{
				// Only compare cell and pre_block limit
				if( scit->x <= pre_block_urx )
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
			}
			else if( svit != svia_low.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via 
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( svit != svia_low.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else
				cout << "List error in cell" << endl;
		}
		else if( svit != svia_low.end() && currentX == svit->x )			// A row with via
		{ 
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			
			// Move to next via
			if( svit != svia_low.end() )
				svit++;

			if( svit == svia_low.end() )					// After move to next. If via list become NULL
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else if( scit == scell_low.end() )				// With no cell left
			{
				if( svit->x <= pre_block_urx )
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
			}
			else if( scit != scell_low.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else 
			{
				cout << "List error in via pre_low" << endl;
				cout << "currentX: " << fixed << setprecision(3) << currentX << endl 
						<< "via: " << fixed << setprecision(3) << svit->x << " / " << svit->y << endl 
						<< "cell: " << scit->name << " " << fixed << setprecision(3) << scit->x << endl;
				exit(1);
			}
		}
		else if( scit == scell_low.end() || svit == svia_low.end() ||
				( currentX == pre_block_llx && currentX != scit->x && currentX != svit->x ) )	// No cell and via left
		{
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( pre_block_llx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( pre_block_llx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";

			if( scit != scell_low.end() && svit != svia_low.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_low.end() && svit != svia_low.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_low.end() )		
			{
				if( svit == svia_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_low.end() )
			{
				if( scit == scell_low.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_lly )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else
				cout << "List error low" << endl;
		}
		else
			cout << "Error currentX" << endl;
	}

	// Check dummy point at the end of a metal row
	if( block_urx == scit->x || block_urx == svit->x )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( block_urx == scit->x )
		{
			if( PG_pattern == true )
			{
				cout << "N" << scit->name << "\t\t";
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			}
			else
			{
				cout << "Ng" << scit->name << "\t\t";
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			}
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else if( block_urx == svit->x )
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_lly )*1000 << "\t\t";
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else
			cout << "Missing end dummy point" << endl;
	}
}

void Generate_point_middle( float block_y, list<cell_list>& cell, list<svia_list>& svia_middle )
{
	cout << "* Block " << fixed << setprecision(3) << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
	cout << "* Wire Middle" << endl;

	float cellx = 0;
	if( cell.empty() )
		cellx = -1;
	else
		cellx = cell.begin()->x;
	float sviax = 0;
	if( svia_middle.empty() )
		sviax = -1;
	else
		sviax = svia_middle.begin()->x;

	// Signal for begin point for a dummy point on the metal row
	bool bflag = false;
	float currentX = 0;
	int type = begintype( block_llx, cellx, sviax );
	if( type == 1 )			// block
		currentX = block_llx;
	else if( type == 2 )	// cell
		currentX = cellx;
	else if( type == 3 )	// via
		currentX = sviax;
	else
		cout << "Undefined begin type" << endl;
	
	list<cell_list>::iterator cit = cell.begin();
	list<svia_list>::iterator svit = svia_middle.begin();
	// Testcase debug "Voltage input points for taking away high_level PDN"
	ofstream outFile( "Input.sp", ios::out | ios::app );
	outFile << "* middle / Block " << fixed << setprecision(3)
			<< block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
	for( list<svia_list>::iterator it=svia_middle.begin(); it!=svia_middle.end(); it++ )
	{
		if( PG_pattern == false )
		{
			outFile << "Rp_input" << pcount << "\tinput\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			pcount++;
		}
		else
		{
			outFile << "Rg_input" << gcount << "\tGND\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			gcount++;
		}
	}
	outFile.close();
	
	while( currentX != block_urx )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( currentX == block_llx && bflag == false )
		{
			bflag = true;
			if( PG_pattern == false )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_y )*1000 << "\t\t";

			if( cit != cell.end() && svit != svia_middle.end() && cit->x < svit->x )
			{
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else if( cit != cell.end() && svit != svia_middle.end() && svit->x < cit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( cit == cell.end() )		
			{
				if( svit == svia_middle.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_middle.end() )
			{
				if( cit == cell.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == false )
						cout << "N" << cit->name << "\t\t";
					else
						cout << "Ng" << cit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
					currentX = cit->x;
				}
			}
		}
		else if( cit != cell.end() && currentX == cit->x ) 			// A row with cell
		{
			if( PG_pattern == false )
				cout << "N" << cit->name << "\t\t";
			else
				cout << "Ng" << cit->name << "\t\t";

			// Move to next cell
			if( cit != cell.end() )
				cit++;

			if( cit == cell.end() )					// After move to next. If cell list become NULL
			{
				if( svit == svia_middle.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_middle.end() )	// With no via left
			{
				// Only compare cell and block limit
				if( cit->x <= block_urx )
				{
					if( PG_pattern == false )
						cout << "N" << cit->name << "\t\t";
					else
						cout << "Ng" << cit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
					currentX = cit->x;
				}
				else
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( svit != svia_middle.end() && cit->x < svit->x )	// Compare distance, cell is smaller than via 
			{
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else if( svit != svia_middle.end() && svit->x < cit->x )	// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( cit != cell.end() && svit != svia_middle.end() && cit->x == svit->x )	// Cell and via are same distance
			{ // Cell first
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else
				cout << "List error in cell" << endl;
			
			// Debug
/*			if( cptr != NULL )
				cout << "currentX/sclptr: " << currentX << "/" << cptr->x << endl;
			else 
				cout << "currentX/NULL: " << currentX << endl;
*/		
		}
		else if( svit != svia_middle.end() && currentX == svit->x )		// A row with via
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";

			// Move to next via
			if( svit != svia_middle.end() )
				svit++;

			if( svit == svia_middle.end() )				// After move to next. If via list become NULL
			{
				if( cit == cell.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == false )
						cout << "N" << cit->name << "\t\t";
					else
						cout << "Ng" << cit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
					currentX = cit->x;
				}
			}
			else if( cit == cell.end() )				// With no cell left
			{
				if( svit->x <= block_urx )
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
				else
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( cit != cell.end() && cit->x < svit->x )	// Compare distance, cell is smaller than via
			{
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else if( cit != cell.end() && svit->x < cit->x )	// Compare distance, via is smaller than cell
			{ 
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( cit != cell.end() && svit != svia_middle.end() && svit->x == cit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else 
			{
				cout << "List error in via middle" << endl;
				cout << "currentX: " << fixed << setprecision(3) << currentX << endl 
						<< "via: " << fixed << setprecision(3) << svit->x << " / " << svit->y << endl 
						<< "cell: " << cit->name << " " << fixed << setprecision(3) << cit->x << endl;
				exit(1);
			}
		}
		else if( cit == cell.end() || svit == svia_middle.end() ||
			( currentX == block_llx && currentX != cit->x && currentX != svit->x ) )	// No cell and via
		{
			if( PG_pattern == false )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_y )*1000 << "\t\t";

			if( cit != cell.end() && svit != svia_middle.end() && cit->x < svit->x )
			{
				if( PG_pattern == false )
					cout << "N" << cit->name << "\t\t";
				else
					cout << "Ng" << cit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
				currentX = cit->x;
			}
			else if( cit != cell.end() && svit != svia_middle.end() && svit->x < cit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( cit == cell.end() )		
			{
				if( svit == svia_middle.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_middle.end() )
			{
				if( cit == cell.end() )
				{
					if( PG_pattern == false )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == false )
						cout << "N" << cit->name << "\t\t";
					else
						cout << "Ng" << cit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( cit->x - currentX ) << "u'" << endl;
					currentX = cit->x;
				}
			}
			else
				cout << "List error middle" << endl;
		}
		else
			cout << "Error currentX" << endl;
	}
	
	// Check dummy point at the end of a metal row
	if( block_urx == cit->x || block_urx == svit->x )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( block_urx == cit->x )
		{
			if( PG_pattern == false )
			{
				cout << "N" << cit->name << "\t\t";
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			}
			else
			{
				cout << "Ng" << cit->name << "\t\t";
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			}
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else if( block_urx == svit->x )
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			if( PG_pattern == false )
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_y )*1000 << "\t\t";
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else
			cout << "Missing end dummy point" << endl;
	}
}

void Generate_point_high( list<scell_list>& scell_high, list<svia_list>& svia_high )
{
	cout << "* Wire High" << endl;
	
	float scellx = 0;
	if( scell_high.empty() )
		scellx = -1;
	else
		scellx = scell_high.begin()->x;
	float sviax = 0;
	if( svia_high.empty() )
		sviax = -1;
	else
		sviax = svia_high.begin()->x;

	// Signal for begin point for a dummy point on the metal row
	bool bflag = false;
	float currentX = 0;
	int type = begintype( block_llx, scellx, sviax );
	if( type == 1 )			// block
		currentX = block_llx;
	else if( type == 2 )	// cell
		currentX = scellx;
	else if( type == 3 )	// via
		currentX = sviax;
	else
		cout << "Undefined begin type" << endl;
	
	list<scell_list>::iterator scit = scell_high.begin();
	list<svia_list>::iterator svit = svia_high.begin();
	// Testcase debug "Voltage input points for taking away high_level PDN"
	ofstream outFile( "Input.sp", ios::out | ios::app );
	outFile << "* high / Block " << fixed << setprecision(3)
			<< block_llx << " " << block_lly << " " << block_urx << " " << block_ury  << endl;
	for( list<svia_list>::iterator it=svia_high.begin(); it!=svia_high.end(); it++ )
	{
		if( PG_pattern == true )
		{
			outFile << "Rp_input" << pcount << "\tinput\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			pcount++;
		}
		else
		{
			outFile << "Rg_input" << gcount << "\tGND\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			gcount++;
		}
	}
	outFile.close();
	
	while( currentX != block_urx )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( currentX == block_llx && bflag == false )
		{
			bflag = true;
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";

			if( scit != scell_high.end() && svit != svia_high.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_high.end() )		
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
		}
		else if( scit != scell_high.end() && currentX == scit->x ) 			// A row with cell
		{
			if( PG_pattern == true )
				cout << "N" << scit->name << "\t\t";
			else
				cout << "Ng" << scit->name << "\t\t";

			// Move to next cell
			if( scit != scell_high.end() )
				scit++;

			if( scit == scell_high.end() )				// After move to next. If cell list become NULL
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3)<< ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )								// With no via left
			{
				// Only compare cell and block limit
				if( scit->x <= block_urx )
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( svit != svia_high.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via 
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( svit != svia_high.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && scit->x == svit->x )	// Cell and via are same distance
			{ 
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else
				cout << "List error in cell" << endl;
		}
		else if( svit != svia_high.end() && currentX == svit->x )			// A row with via
		{ 
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			
			// Move to next via
			if( svit != svia_high.end() )
				svit++;

			if( svit == svia_high.end() )					// After move to next. If via list become NULL
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else if( scit == scell_high.end() )				// With no cell left
			{
				if( svit->x <= block_urx )
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
			}
			else if( scit != scell_high.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else 
			{
				cout << "List error in via high" << endl;
				cout << "currentX: " << fixed << setprecision(3) << currentX << endl 
						<< "via: " << fixed << setprecision(3) << svit->x << " / " << svit->y << endl 
						<< "cell: " << scit->name << " " << fixed << setprecision(3) << scit->x << endl;
				exit(1);
			}
		}
		else if( scit == scell_high.end() || svit == svia_high.end() ||
			( currentX == block_llx && currentX != scit->x && currentX != svit->x ) )	// No cell and via left
		{
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";

			if( scit != scell_high.end() && svit != svia_high.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_high.end() )		
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else
				cout << "List error low" << endl;
		}
		else
			cout << "Error currentX" << endl;
	}

	// Check dummy point at the end of a metal row
	if( block_urx == scit->x || block_urx == svit->x )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( block_urx == scit->x )
		{
			if( PG_pattern == true )
			{
				cout << "N" << scit->name << "\t\t";
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			}
			else
			{
				cout << "Ng" << scit->name << "\t\t";
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			}
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else if( block_urx == svit->x )
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else
			cout << "Missing end dummy point" << endl;
	}
}

void Generate_point_high_previous( list<scell_list>& scell_high, list<svia_list>& svia_high )
{
	cout << "* Wire High" << endl;
	
	float scellx = 0;
	if( scell_high.empty() )
		scellx = -1;
	else
		scellx = scell_high.begin()->x;
	float sviax = 0;
	if( svia_high.empty() )
		sviax = -1;
	else
		sviax = svia_high.begin()->x;

	// Signal for begin point for a dummy point on the metal row
	bool bflag = false;
	float currentX = 0;
	int type = begintype( pre_block_llx, scellx, sviax );
	if( type == 1 )			// pre_block
		currentX = pre_block_llx;
	else if( type == 2 )	// cell
		currentX = scellx;
	else if( type == 3 )	// via
		currentX = sviax;
	else
		cout << "Undefined begin type" << endl;
	
	list<scell_list>::iterator scit = scell_high.begin();
	list<svia_list>::iterator svit = svia_high.begin();
	// Testcase debug "Voltage input points for taking away high_level PDN"
	ofstream outFile( "Input.sp", ios::out | ios::app );
	outFile << "* Pre_block high / Block " << fixed << setprecision(3)
			<< pre_block_llx << " " << pre_block_lly << " " << pre_block_urx << " " << pre_block_ury << endl;
	for( list<svia_list>::iterator it=svia_high.begin(); it!=svia_high.end(); it++ )
	{
		if( PG_pattern == true )
		{
			outFile << "Rp_input" << pcount << "\tinput\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			pcount++;
		}
		else
		{
			outFile << "Rg_input" << gcount << "\tGND\t" 
					<< "Nv6_" << fixed << setprecision(0) << ( it->x )*1000 << "_" << ( it->y )*1000 << "\t" << "0" << endl;
			gcount++;
		}
	}
	outFile.close();
	
	while( currentX != pre_block_urx )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( currentX == block_llx && bflag == false )
		{
			bflag = true;
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_llx )*1000 << "_" << ( block_ury )*1000 << "\t\t";

			if( scit != scell_high.end() && svit != svia_high.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_high.end() )		
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
					currentX = block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
		}
		else if( scit != scell_high.end() && currentX == scit->x ) 			// A row with cell
		{
			if( PG_pattern == true )
				cout << "N" << scit->name << "\t\t";
			else
				cout << "Ng" << scit->name << "\t\t";

			// Move to next cell
			if( scit != scell_high.end() )
				scit++;

			if( scit == scell_high.end() )				// After move to next. If cell list become NULL
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3)<< ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )								// With no via left
			{
				// Only compare cell and pre_block limit
				if( scit->x <= pre_block_urx )
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
			}
			else if( svit != svia_high.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via 
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( svit != svia_high.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && scit->x == svit->x )	// Cell and via are same distance
			{ 
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else
				cout << "List error in cell" << endl;
		}
		else if( svit != svia_high.end() && currentX == svit->x )			// A row with via
		{ 
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			
			// Move to next via
			if( svit != svia_high.end() )
				svit++;

			if( svit == svia_high.end() )					// After move to next. If via list become NULL
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else if( scit == scell_high.end() )				// With no cell left
			{
				if( svit->x <= pre_block_urx )
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
			}
			else if( scit != scell_high.end() && scit->x < svit->x )		// Compare distance, cell is smaller than via
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit->x < scit->x )		// Compare distance, via is smaller than cell
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x == scit->x )	// Cell and via are same distance
			{ // Only deal with cell, via for next iteration
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else 
			{
				cout << "List error in via pre_high" << endl;
				cout << "currentX: " << fixed << setprecision(3) << currentX << endl 
						<< "via: " << fixed << setprecision(3) << svit->x << " / " << svit->y << endl 
						<< "cell: " << scit->name << " " << fixed << setprecision(3) << scit->x << endl;
				exit(1);
			}
		}
		else if( scit == scell_high.end() || svit == svia_high.end() ||
			( currentX == pre_block_llx && currentX != scit->x && currentX != svit->x ) )	// No cell and via left
		{
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( pre_block_llx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( pre_block_llx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";

			if( scit != scell_high.end() && svit != svia_high.end() && scit->x < svit->x )
			{
				if( PG_pattern == true )
					cout << "N" << scit->name << "\t\t";
				else
					cout << "Ng" << scit->name << "\t\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
				currentX = scit->x;
			}
			else if( scit != scell_high.end() && svit != svia_high.end() && svit->x < scit->x )
			{
				cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
				cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
				currentX = svit->x;
			}
			else if( scit == scell_high.end() )		
			{
				if( svit == svia_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( svit->x - currentX ) << "u'" << endl;
					currentX = svit->x;
				}
			}
			else if( svit == svia_high.end() )
			{
				if( scit == scell_high.end() )
				{
					if( PG_pattern == true )
						cout << "N" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					else
						cout << "Ng" << fixed << setprecision(0) << ( pre_block_urx )*1000 << "_" << ( pre_block_ury )*1000 << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( pre_block_urx - currentX ) << "u'" << endl;
					currentX = pre_block_urx;
				}
				else
				{
					if( PG_pattern == true )
						cout << "N" << scit->name << "\t\t";
					else
						cout << "Ng" << scit->name << "\t\t";
					cout << "'R_M1*" << fixed << setprecision(3) << ( scit->x - currentX ) << "u'" << endl;
					currentX = scit->x;
				}
			}
			else
				cout << "List error low" << endl;
		}
		else
			cout << "Error currentX" << endl;
	}

	// Check dummy point at the end of a metal row
	if( block_urx == scit->x || block_urx == svit->x )
	{
		counter++;

		cout << "R" << counter << "\t\t";
		if( block_urx == scit->x )
		{
			if( PG_pattern == true )
			{
				cout << "N" << scit->name << "\t\t";
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			}
			else
			{
				cout << "Ng" << scit->name << "\t\t";
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			}
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else if( block_urx == svit->x )
		{
			cout << "Nv1_" << fixed << setprecision(0) << ( svit->x )*1000 << "_" << ( svit->y )*1000 << "\t";
			if( PG_pattern == true )
				cout << "N" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			else
				cout << "Ng" << fixed << setprecision(0) << ( block_urx )*1000 << "_" << ( block_ury )*1000 << "\t\t";
			cout << "'R_M1*" << fixed << setprecision(3) << ( block_urx - currentX ) << "u'" << endl;
		}
		else
			cout << "Missing end dummy point" << endl;
	}
}

int begintype( float block, float cell, float via )
{
	int type = -1;
	float min = block;

	if( cell == -1 )
	{
		if( via == -1 )
			return type = 1;
		else if( via < block )
			return type = 3;
		else
			return type = 1;
	}
	else if( via == -1 )
	{
		if( cell == -1 )
			return type = 1;
		else if( cell < block )
			return type = 2;
		else 
			return type = 1;
	}
	else
	{
		if( cell < block && cell < via )
			min = cell;
		if( via < block && via < cell )
			min = via;

		if( min == block )
			type = 1;
		else if( min == cell )
			type = 2;
		else if( min == via )
			type = 3;
	}

	return type;
}

void Generate_measurement_power( list<cell_list>& cell )
{	// Format: .MEAS TRAN voltage_avg_n111   AVG V(N1_1_1)   FROM=150ps TO=250ps
	ofstream outFile( "Measure_voltage.sp", ios::out | ios::app );

	outFile << "* Measure Func POWER" << endl;
	outFile << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;

	list<cell_list>::iterator cit = cell.begin();
	while( cit != cell.end() )
	{
		outFile << ".MEAS TRAN voltage_avg_n" << cit->name << "\t"
				<< "AVG V(N" << cit->name << ")\t"
				<< "FROM=150ps" << " " << "TO=250ps" <<endl;

		cit++;
	}

	outFile.close();
}

void Generate_measurement_ground( list<cell_list>& cell )
{	// Format:  .MEAS TRAN voltage_avg_ng111  AVG V(Ng1_1_1)  FROM=150ps TO=250ps
	ofstream outFile( "Measure_ground.sp", ios::out | ios::app );

	outFile << "* Measure Func GND" << endl;
	outFile << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;

	list<cell_list>::iterator cit = cell.begin();
	while( cit != cell.end() )
	{
		outFile << ".MEAS TRAN voltage_avg_ng" << cit->name << "\t"
				<< "AVG V(Ng" << cit->name << ")\t"
				<< "FROM=150ps" << " " << "TO=250ps" <<endl;

		cit++;
	}

	outFile.close();
}

void Generate_cell_voltage_drop( list<cell_list>& cell )
{	// Generate cell current
	ofstream outFile( "Cell_current.sp", ios::out | ios::app );

	outFile << "* CELL voltage drop by current" << endl;
	outFile << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;
	
	list<cell_list>::iterator cit = cell.begin();
	while( cit != cell.end() )
	{
		outFile << "I" << cell_counter << "\t" << "N" << cit->name << "\t\t" 
				<< "Ng" << cit->name << "\t\t" 
				<< fixed << setprecision(3) << cit->current << "u" << endl;

		cell_counter++;
		cit++;
	}

	outFile.close();
}

void Generate_measurement_cell( list<cell_list>& cell )
{	// Format: .MEAS TRAN voltage_drop_n111   AVG V( N1_1_1,  Ng1_1_1)  FROM=150ps TO=250ps
	ofstream outFile( "Voltage_eff.sp", ios::out | ios::app );

	outFile << "* Measure Func CELL" << endl;
	outFile << "* Block " << block_llx << " " << block_lly << " " << block_urx << " " << block_ury << endl;

	list<cell_list>::iterator cit = cell.begin();
	while( cit != cell.end() )
	{
		outFile << ".MEAS TRAN voltage_eff_n" << cit->name << "\t"
				<< "AVG V(N" << cit->name << ", " << "Ng" << cit->name << ")\t"
				<< "FROM=150ps" << " " << "TO=250ps" <<endl;

		cit++;
	}

	outFile.close();
}
