//high_level_PDN.cpp
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstring>
#include <list>
#include <sstream>
#include <set>
#include <algorithm>
#include <cctype>
#include <cmath>
using namespace std;

// Remove only repeated, explicitly zero-length M6/M7 constraints between
// the same pair of SPICE node names. Keep one tie for distinct nodes.
static void emit_unique_zero_ties(const string& text,
                                  set<pair<string, string> >& ties)
{
	istringstream lines(text);
	string line;
	while (getline(lines, line))
	{
		istringstream fields(line);
		string element, a, b, expression, extra;
		bool zero_tie = false;
		if (fields >> element >> a >> b >> expression && !(fields >> extra))
		{
			const string m6("'Rs_M6*0.000u/");
			const string m7("'Rs_M7*0.000u/");
			size_t pos = expression.compare(0, m6.size(), m6) == 0 ? m6.size() :
			             expression.compare(0, m7.size(), m7) == 0 ? m7.size() : 0;
			if (pos)
			{
				char *end = NULL;
				double width = strtod(expression.c_str() + pos, &end);
				zero_tie = end != expression.c_str() + pos &&
				           strcmp(end, "u'") == 0 && isfinite(width) && width > 0;
			}
		}
		if (zero_tie)
		{
			transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return tolower(c); });
			transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return tolower(c); });
			if (a == b) continue;
			if (b < a) swap(a, b);
			if (!ties.insert(make_pair(a, b)).second) continue;
		}
		cout << line << '\n';
	}
}

typedef struct
{
	bool PG;	// Power->True Ground->False

	float x;
	float y;
} bumplist;
typedef struct
{
	char metal_layer[ 1000 ];
	
	float llx;
	float lly;
	float urx;
	float ury;

	float x;
	float y;
} metal;
typedef struct
{
	char via_layer[ 1000 ];

	float x;
	float y;
} via;

float pdn_block_llx, pdn_block_lly, pdn_block_urx, pdn_block_ury;
int counter = 0;
int m6_counter = 0;
int m7_counter = 0;
int bump_counter = 0;
int P_counter = 1;
int G_counter = 1;
int v6_counter = 1;
int v7_counter = 1;
int v8_counter = 1;
int v9_counter = 1;

bool compare_bumpx( const bumplist &first, const bumplist &second )
{
	return first.x < second.x;
}
bool compare_bumpy( const bumplist &first, const bumplist &second )
{
	return first.y < second.y;
}
bool same_bump_location( const bumplist &first, const bumplist &second )
{
	return ( first.x == second.x && first.y == second.y );	
}
bool compare_metalx( const metal &first, const metal &second )
{
	return first.x < second.x;
}
bool compare_metaly( const metal &first, const metal &second )
{
	return first.y < second.y;
}
bool compare_viax( const via &first, const via &second )
{
	return first.x < second.x;
}
bool compare_viay( const via &first, const via &second )
{
	return first.y < second.y;
}
//bool compare_via_y( const via &first, const via &second )
//{
//	return first.y < second.y;
//}
bool compare_via_y_x( const via &first, const via &second )
{
	if( first.y == second.y )
		return first.x < second.x;
	else
		return compare_viay(first, second);
}
bool same_via_location( const via &first, const via &second )
{
	return ( first.x == second.x && first.y == second.y );
}

void Build( list<bumplist> & , list<metal> & , list<metal> & , list<metal> & , 
			list<via> & , list<via> & , list<via> & , list<via> & , list<via> &  );
void Generate_bump( list<bumplist> &  );
void Generate_bumpMRDLviardl( list<bumplist> & , list<via> & , float  , float  , float  , float  , float  , float   );
void Generate_M7( list<via> & , list<via> & , float  , float  , float  , float  , float  , float   );
void Generate_M6( list<via> & , list<via> & , float  , float  , float  , float  , float  , float   );
void Remove_redundant( list<via> & );
void Generate_via( list<via> & , list<via> & , list<via> & , list<via> &  );
int begintype( float  , float  , float   );
int endtype( float  , float  , float   );

int main(int argc, char * argv[] )
{
	if( argc < 2 )	// No input file
	{	
		cout << "Error! Input the file" << endl;
		exit( 0 );
	}

	int metal_info_counter = -1;
	int block_info_counter = -1;
	char buff[ 1000 ];
	char* tokptr = NULL;
	int multiblock = 0;
	
	ifstream inFile( argv[1] );
	// Create bump list
	list<bumplist> bump;
	// Create metal list
	list<metal> MRDL;
	list<metal> M7;
	list<metal> M6;
	// Create via list
	list<via> via5;
	list<via> via6;
	list<via> via7;
	list<via> via8;
	list<via> viardl;

	while( !inFile.eof() )
	{
		inFile.getline( buff, 10000 );
		tokptr = strtok( buff, ".\\\n' " );

		if( tokptr == NULL )
			continue;
		else if( strcmp( tokptr, "#" ) == 0 )
			continue;
		
		if( strcmp( tokptr, "pdn_block" ) == 0 )
		{
			multiblock++;
			if( multiblock > 1 )
			{
				Build( bump, MRDL, M7, M6, via5, via6, via7, via8, viardl );
				multiblock--;

				bump.clear();
				MRDL.clear();
				M7.clear();
				M6.clear();
				via5.clear();
				via6.clear();
				via7.clear();
				via8.clear();
				viardl.clear();
			}
			
			block_info_counter = -1;
			tokptr = strtok( NULL, "{ } " );
			
			while( tokptr != NULL )
			{
				block_info_counter++;
				if( block_info_counter == 0 )		// Get PDN block llx
					pdn_block_llx = atof( tokptr );
				else if( block_info_counter == 1 )	// Get PDN block lly
					pdn_block_lly = atof( tokptr );
				else if( block_info_counter == 2 )	// Get PDN block urx
					pdn_block_urx = atof( tokptr );
				else if( block_info_counter == 3 )	// Get PDN block ury
					pdn_block_ury = atof( tokptr );
				else
					cout << "Undefined PDN block information" << endl;

				tokptr = strtok( NULL, "{ } " );
			}
		}
		else if( strcmp( tokptr, "bump" ) == 0 )
		{
			bumplist newbump;
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
			// Get bump information
			newbump.x = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
			newbump.y = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
//			cout << "Now pg " << tokptr << endl;
			if( strcmp( tokptr, "P" ) == 0 )
				newbump.PG = true;
			else if( strcmp( tokptr, "G" ) == 0 )
				newbump.PG = false;
			else
				cout << "Unknow bump P/G" << endl;

			bump.push_back( newbump );
		}
		else if( strcmp( tokptr, "metal" ) == 0 )
		{
			metal_info_counter = -1;
			tokptr = strtok( NULL, "{ }\\\n\r\' " );

			// Get cell information
			metal newmetal;
			while( tokptr != NULL )
			{
				metal_info_counter++;
				if( metal_info_counter == 0 )	// Get metal llx
					newmetal.llx = atof( tokptr );
				else if( metal_info_counter == 1 )	// Get metal lly
					newmetal.lly = atof( tokptr );
				else if( metal_info_counter == 2 )	// Get metal urx
					newmetal.urx = atof( tokptr );
				else if( metal_info_counter == 3 )	// Get metal ury
					newmetal.ury = atof( tokptr );
				else if( metal_info_counter == 4 )	// Get metal layer
					strcpy( newmetal.metal_layer, tokptr );
				else if( metal_info_counter == 5 );	// Skip P/G information
				else
					cout << "Undefined metal information" << endl;		

				tokptr = strtok( NULL, "{ }\\\n\r\' " );
			}
			// Calculate X & Y
			newmetal.x = ( newmetal.llx + newmetal.urx ) / 2;
			newmetal.y = ( newmetal.lly + newmetal.ury ) / 2;

			if( strcmp( newmetal.metal_layer, "MRDL" ) == 0 )
				MRDL.push_back( newmetal );
			else if( strcmp( newmetal.metal_layer, "M7" ) == 0 )
				M7.push_back( newmetal );
			else if( strcmp( newmetal.metal_layer, "M6" ) == 0 )
				M6.push_back( newmetal );
		}
		else if( strcmp( tokptr, "via" ) == 0 )
		{
			via newvia;
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
			newvia.x = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
			newvia.y = atof( tokptr );
			tokptr = strtok( NULL, "{ }\\\n\r\' " );
			strcpy( newvia.via_layer, tokptr );

			if( strcmp( newvia.via_layer, "VIA5" ) == 0 )
				via5.push_back( newvia );
			else if( strcmp( newvia.via_layer, "VIA6" ) == 0 )
				via6.push_back( newvia );
			else if( strcmp( newvia.via_layer, "VIA7" ) == 0 )
				via7.push_back( newvia );
			else if( strcmp( newvia.via_layer, "VIA8" ) == 0 )
				via8.push_back( newvia );
			else if( strcmp( newvia.via_layer, "VIARDL" ) == 0 )
				viardl.push_back( newvia );
		}
	}
	inFile. close();

	// Build last block
	if( multiblock == 1 )
		Build( bump, MRDL, M7, M6, via5, via6, via7, via8, viardl );

	// Free
	bump.clear();
	MRDL.clear();
	M7.clear();
	M6.clear();
	via5.clear();
	via6.clear();
	via7.clear();
	via8.clear();
	viardl.clear();
	
	return 0;
}

void Build( list<bumplist> &bump, list<metal> &MRDL, list<metal> &M7, list<metal> &M6, 
			list<via> &via5, list<via> &via6, list<via> &via7, list<via> &via8, list<via> &viardl )
{
	float metal_x, metal_y;
	float metal_llx, metal_lly, metal_urx, metal_ury;
	
	// Sort
	// For MRDL generate
	bump.sort( compare_bumpx );
	MRDL.sort( compare_metalx );
	viardl.sort( compare_viax );
	// Generate Bump input
	counter = bump_counter;
	Generate_bump( bump );
	// Generate Bump&MRDL&VIA9
	list<bumplist> current_bump;
	list<via> current_via;
	for( list<metal>::iterator mrdlit=MRDL.begin(); mrdlit!=MRDL.end(); mrdlit++ )
	{
		metal_x = mrdlit->x;
		metal_y = mrdlit->y;
		metal_llx = mrdlit->llx;
		metal_lly = mrdlit->lly;
		metal_urx = mrdlit->urx;
		metal_ury = mrdlit->ury;

		for( list<bumplist>::iterator bit=bump.begin(); bit!=bump.end(); bit++ )
			if( bit->x == mrdlit->x && bit->y >= mrdlit->lly && bit->y <= mrdlit->ury )
			{
				bumplist newcurrentbump;
				newcurrentbump.x = bit->x;
				newcurrentbump.y = bit->y;
				current_bump.push_back( newcurrentbump );
			}
		for( list<via>::iterator vit=viardl.begin(); vit!=viardl.end(); vit++ )
			if( vit->x == mrdlit->x && vit->y >= mrdlit->lly && vit->y <= mrdlit->ury )
			{
				via newvia;
				newvia.x = vit->x;
				newvia.y = vit->y;
				current_via.push_back( newvia );
			}
		current_bump.sort( compare_bumpy );
		current_bump.unique( same_bump_location );
		current_via.sort( compare_viay );
		current_via.unique( same_via_location );

		Generate_bumpMRDLviardl( current_bump, current_via, metal_x, metal_y, metal_llx, metal_lly, metal_urx, metal_ury );
		bump_counter = counter;
		current_bump.clear();
		current_via.clear();
	}
	
	// For M7 generate
	M7.sort( compare_metaly );
	via7.sort( compare_viay );
	via6.sort( compare_viay );
	// Generate VIA7&M7&VIA6
	counter = m7_counter;
	set<pair<string, string> > zero_ties;
	list<via> current_via7;
	list<via> current_via6;
	for( list<metal>::iterator mit=M7.begin(); mit!=M7.end(); mit++ )
	{
		metal_x = mit->x;
		metal_y = mit->y;
		metal_llx = mit->llx;
		metal_lly = mit->lly;
		metal_urx = mit->urx;
		metal_ury = mit->ury;
		
		for( list<via>::iterator vit7=via7.begin(); vit7!=via7.end(); vit7++ )
			if( vit7->y == mit->y && vit7->x >= mit->llx && vit7->x <= mit->urx )
			{
				via newvia;
				newvia.x = vit7->x;
				newvia.y = vit7->y;
				current_via7.push_back( newvia );
			}
		for( list<via>::iterator vit6=via6.begin(); vit6!=via6.end(); vit6++ )
			if( vit6->y == mit->y && vit6->x >= mit->llx && vit6->x <= mit->urx )
			{
				via newvia;
				newvia.x = vit6->x;
				newvia.y = vit6->y;
				current_via6.push_back( newvia );
			}
		current_via7.sort( compare_viax );
		current_via7.unique( same_via_location );
		current_via6.sort( compare_viax );
		current_via6.unique( same_via_location );

		ostringstream generated;
		streambuf *previous = cout.rdbuf(generated.rdbuf());
		Generate_M7( current_via7, current_via6, metal_x, metal_y, metal_llx, metal_lly, metal_urx, metal_ury );
		cout.rdbuf(previous);
		emit_unique_zero_ties(generated.str(), zero_ties);
		m7_counter = counter;
		current_via7.clear();
		current_via6.clear();
	}

	// For M6 generate
	M6.sort( compare_metalx );
	via6.sort( compare_viax );
	via5.sort( compare_viax );
	// Generate VIA6&M6&FollowPin
	counter = m6_counter;
	current_via6.clear();
	list<via> current_via5;
	for( list<metal>::iterator mit=M6.begin(); mit!=M6.end(); mit++ )
	{
		metal_x = mit->x;
		metal_y = mit->y;
		metal_llx = mit->llx;
		metal_lly = mit->lly;
		metal_urx = mit->urx;
		metal_ury = mit->ury;
		
		for( list<via>::iterator vit6=via6.begin(); vit6!=via6.end(); vit6++ )
			if( vit6->x == mit->x && vit6->y >= mit->lly && vit6->y <= mit->ury )
			{
				via newvia;
				newvia.x = vit6->x;
				newvia.y = vit6->y;
				current_via6.push_back( newvia );
			}
		for( list<via>::iterator vit5=via5.begin(); vit5!=via5.end(); vit5++ )
			if( vit5->x == mit->x && vit5->y >= mit->lly && vit5->y <= mit->ury )
			{
				via newvia;
				newvia.x = vit5->x;
				newvia.y = vit5->y;
				current_via5.push_back( newvia );
			}
		current_via5.sort( compare_viay );
		current_via5.unique( same_via_location );
		current_via6.sort( compare_viay );
		current_via6.unique( same_via_location );

		ostringstream generated;
		streambuf *previous = cout.rdbuf(generated.rdbuf());
		Generate_M6( current_via5, current_via6, metal_x, metal_y, metal_llx, metal_lly, metal_urx, metal_ury );
		cout.rdbuf(previous);
		emit_unique_zero_ties(generated.str(), zero_ties);
		m6_counter = counter;
		current_via5.clear();
		current_via6.clear();
	}

	// Generate all VIA
	Remove_redundant( via6 );
	Remove_redundant( via7 );
	Remove_redundant( via8 );
	Remove_redundant( viardl );
	Generate_via( via6, via7, via8, viardl );	
}

void Generate_bump( list<bumplist> &bump )
{
	ofstream outFile( "Bump_input.sp", ios::out | ios::app );
	outFile << "* Bump P/G input" << endl;
	for( list<bumplist>::iterator bit=bump.begin(); bit!=bump.end(); bit++ )
	{
		if( bit->PG == true )
		{
			outFile << "Rp_input" << P_counter << "\t\tinput\t" << "Nb_"
					<< fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t0" << endl;
			
			P_counter++;
		}
		else if( bit->PG == false )
		{
			outFile << "Rg_input" << G_counter << "\t\tGND\t\t" << "Nb_"
					<< fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t0" << endl;
		
			G_counter++;
		}
		else
			cout << "Unknow Bump P/G" << endl;
	}
	
	outFile.close();
}

void Generate_bumpMRDLviardl( list<bumplist> &current_bump, list<via> &current_via, float metal_x, float metal_y, 
						float metal_llx, float metal_lly, float metal_urx, float metal_ury )
{
	cout << "* MRDL connection" << endl;
	// Same "X" positon sort by "Y"
	current_bump.sort( compare_bumpy );
	current_via.sort( compare_viay );
	for( list<via>::iterator it=current_via.begin(); it!=current_via.end(); it++ )
		if( ( it->y < metal_lly ) || ( it->y > metal_ury ) )
		{
			it = current_via.erase( it );
			it--;
		}

	bool start_point = true;
	float current_position = 0;
	//float end_position = 0;
	//float checkB_b, checkB_e = 0;
	//float checkV_b, checkV_e = 0;
	float metal_width = metal_urx - metal_llx;

//	if( current_bump.empty() )
//	{
//		checkB_b = -1;
//		checkB_e = -1;
//	}
//	else
//	{
//		checkB_b = current_bump.begin()->y;
//		checkB_e = current_bump.rbegin()->y;
//	}
//	if( current_via.empty() )
//	{
//		checkV_b = -1;
//		checkV_e = -1;
//	}
//	else
//	{
//		checkV_b = current_via.begin()->y;
//		checkV_e = current_via.rbegin()->y;
//	}
//	int b_type = begintype( metal_lly, checkB_b, checkV_b );
//	int e_type = endtype( metal_ury, checkB_e, checkV_e );
//	if( b_type == 1 )
//		current_position = metal_lly;
//	else if( b_type == 2 )
//		current_position = current_bump.begin()->y;
//	else if( b_type == 3 )
//		current_position = current_via.begin()->y;
//	else
//		cout << "Unexpected begin type" << endl;
//	if( e_type == 1 )
//		end_position = metal_ury;
//	else if( e_type == 2 )
//		end_position = current_bump.rbegin()->y;
//	else if( e_type == 3 )
//		end_position = current_via.rbegin()->y;
//	else
//		cout << "Unexpected end type" << endl;
//	cout << "Type: " << b_type << " " << e_type << endl;
//	cout << "Position B/E " << current_position << "/" << end_position << endl;

	current_position = metal_lly;
	//consider bump and via at same postion
	list<bumplist>::iterator bit = current_bump.begin();
	list<via>::iterator vit = current_via.begin();
	while( current_position != metal_ury )
	{
		counter++;
		cout << "Rmrdl_" << fixed << setprecision(0) << counter << "\t\t";

		if( current_position == metal_lly && start_point == true )
		{
			start_point = false;
			cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_lly )*1000 << "\t\t";

			if( bit == current_bump.end() )
			{
				if( vit == current_via.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else
				{
					cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
					cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit->y;
				}
			}
			else if( vit == current_via.end() )
			{
				if( bit == current_bump.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else
				{
					cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
					cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = bit->y;
				}
			}
			else if( bit != current_bump.end() && vit != current_via.end() && bit->y < vit->y )
			{		
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
			else if( bit != current_bump.end() && vit != current_via.end() && vit->y < bit->y )
			{	
				cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
				cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit->y;
			}
			else if( bit != current_bump.end() && vit != current_via.end() && bit->y == vit->y )
			{// Bump first
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
		}
		else if( current_position == bit->y )
		{
			cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";

			// Move to next position
			if( bit != current_bump.end() )
				bit++;
			
			if( bit == current_bump.end() )
			{
				if( vit == current_via.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
					cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_ury;
				}
				else if( vit != current_via.end() )
				{
					cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
					cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit->y;
				}
				else
					cout << "Bump.end()&VIA.end() Error" << endl;
			}
			else if( vit == current_via.end() )
			{
				if( bit == current_bump.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
					cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_ury;
				}
				else if( bit != current_bump.end() )
				{
					cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
					cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = bit->y;
				}
			}
			else if( bit != current_bump.end() && vit != current_via.end() && bit->y < vit->y )
			{
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
			else if( bit != current_bump.end() && vit != current_via.end() && vit->y < bit->y )
			{
				cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
				cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit->y;
			}
			else if( bit != current_bump.end() && vit != current_via.end() && bit->y == vit->y )
			{// Bump first
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
		}
		else if( current_position == vit->y )
		{
			cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";

			// Move to next VIA
			if( vit != current_via.end() )
				vit++;

			if( vit == current_via.end() )
			{
				if( bit == current_bump.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else if( bit != current_bump.end() )
				{
					cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
					cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
					current_position = bit->y;
				}
				else
					cout << "VIA.end()&Bump.end() Error" << endl;
			}
			else if( bit == current_bump.end() )
			{	
				if( vit == current_via.end() )
				{
					cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else if( vit != current_via.end() )
				{
					cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
					cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit->y;
				}
			}
			else if( vit != current_via.end() && bit != current_bump.end() && vit->y < bit->y )
			{
				cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
				cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( vit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit->y;
			}
			else if( vit != current_via.end() && bit != current_bump.end() && bit->y < vit->y )
			{
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
			else if( vit != current_via.end() && bit != current_bump.end() && bit->y == vit->y )
			{// Bump first
				cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
				cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( bit->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = bit->y;
			}
		}
		else
			cout << "Error position" << endl;
	}

	// Check dummy point at the end of a metal
	if( metal_ury == bit->y || metal_ury == vit->y )
	{
		counter++;

		cout << "Rmrdl_" << fixed << setprecision(0) << counter << "\t\t";
		if( metal_ury == bit->y )
		{
			cout << "Nb_" << fixed << setprecision(0) << ( bit->x )*1000 << "_" << ( bit->y )*1000 << "\t\t";
			cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";	
			cout <<	"'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
					<< metal_width << "u'" << endl;
		}
		else if( metal_ury == vit->y )
		{
			cout << "Nvm_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t\t";
			cout << "Nm_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";	
			cout << "'Rs_MRDL*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
				<< metal_width << "u'" << endl;
		}
		else
			cout << "Missing dummy point" << endl;
	}
}

void Generate_M7( list<via> &current_via7, list<via> &current_via6, float metal_x, float metal_y, 
						float metal_llx, float metal_lly, float metal_urx, float metal_ury )
{
	cout << "* M7 connection" << endl;
	// Same "Y" positon sort by "X"
	current_via7.sort( compare_viax );
	current_via6.sort( compare_viax );
	for( list<via>::iterator it=current_via7.begin(); it!=current_via7.end(); it++ )
		if( ( it->x < metal_llx ) || ( it->x > metal_urx ) )
		{
			it = current_via7.erase( it );
			it--;
		}
	for( list<via>::iterator it=current_via6.begin(); it!=current_via6.end(); it++ )
		if( ( it->x < metal_llx ) || ( it->x > metal_urx ) )
		{
			it = current_via6.erase( it );
			it--;
		}
/*
	for( list<via>::iterator vit7=current_via7.begin(); vit7!=current_via7.end(); vit7++ )
		cout << "Vit7 " << vit7->x << " " << vit7->y << endl;
	for( list<via>::iterator vit6=current_via6.begin(); vit6!=current_via6.end(); vit6++ )
		cout << "Vit6 " << vit6->x << " " << vit6->y << endl;
*/
	bool start_point = true;
	float current_position = 0;
//	float end_position = 0;
//	float check7_b, check7_e = 0;
//	float check6_b, check6_e = 0;
	float metal_width = metal_ury - metal_lly;

//	if( current_via7.empty() )
//	{
//		check7_b = -1;
//		check7_e = -1;
//	}
//	else
//	{
//		check7_b = current_via7.begin()->x;
//		check7_e = current_via7.rbegin()->x;
//	}
//	if( current_via6.empty() )
//	{
//		check6_b = -1;
//		check6_e = -1;
//	}
//	else
//	{
//		check6_b = current_via6.begin()->x;
//		check6_e = current_via6.rbegin()->x;
//	}
//	int b_type = begintype( metal_llx, check7_b, check6_b );
//	int e_type = endtype( metal_urx, check7_e, check6_e );
//	cout << "B " << b_type << " E " << e_type << endl;
//	if( b_type == 1 )
//		current_position = metal_llx;
//	else if( b_type == 2 )
//		current_position = current_via7.begin()->x;
//	else if( b_type == 3 )
//		current_position = current_via6.begin()->x;
//	else
//		cout << "Unexpected begin type" << endl;
//	if( e_type == 1 )
//		end_position = metal_urx;
//	else if( e_type == 2 )
//		end_position = current_via7.rbegin()->x;
//	else if( e_type == 3 )
//		end_position = current_via6.rbegin()->x;
//	else
//		cout << "Unexpected end type" << endl;

	current_position = metal_llx;
	//consider bump and via at same postion
	list<via>::iterator vit7 = current_via7.begin();
	list<via>::iterator vit6 = current_via6.begin();
	while( current_position != metal_urx )
	{
		counter++;
		cout << "Rm7_" << fixed << setprecision(0) << counter << "\t\t";
//		cout << "CurrentX " << current_position << endl;

		if( current_position == metal_llx && start_point == true )
		{
			start_point = false;
			cout << "N7_" << fixed << setprecision(0) << ( metal_llx )*1000 << "_" << ( metal_y )*1000 << "\t\t";

			if( vit7 == current_via7.end() )
			{
				if( vit6 == current_via6.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
		            cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_urx;
				}
				else
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->x;
				}
			}
			else if( vit6 == current_via6.end() )
			{
				if( vit7 == current_via7.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
		            cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_urx;
				}
				else
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
					cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit7->x;
				}
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit7->x == vit6->x )
			{// VIA7 first
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit7->x;
				vit6++;
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit7->x < vit6->x )
			{		
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit7->x;
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit6->x < vit7->x )
			{	
				cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->x;
			}
		}
		else if( current_position == vit7->x )
		{
			cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";

			// Move to next position
			if( vit7 != current_via7.end() )
				vit7++;
			
			if( vit7 == current_via7.end() )
			{
				if( vit6 == current_via6.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_urx;
				}
				else if( vit6 != current_via6.end() )
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->x;
				}
				else
					cout << "VIA7.end()&VIA6.end() Error" << endl;
			}
			else if( vit6 == current_via6.end() )
			{
				if( vit7 == current_via7.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_urx;
				}
				else if( vit7 != current_via7.end() )
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit7->x;
				}
				else
					cout << "VIA7.end()&VIA6.end() Error" << endl;
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit7->x == vit6->x )
			{// VIA7 first
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" << metal_width << "u'" << endl;
				current_position = vit7->x;
				vit6++;
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit7->x < vit6->x )
			{
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit7->x;
			}
			else if( vit7 != current_via7.end() && vit6 != current_via6.end() && vit6->x < vit7->x )
			{
				cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->x;
			}
		}
		else if( current_position == vit6->x )
		{
			cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";

			// Move to next VIA
			if( vit6 != current_via6.end() )
				vit6++;

			if( vit6 == current_via6.end() )
			{
				if( vit7 == current_via7.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
		            cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_urx;
				}
				else if( vit7 != current_via7.end() )
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
					cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit7->x;
				}
				else
					cout << "VIA6.end()&VIA7.end() Error" << endl;
			}
			else if( vit7 == current_via7.end() )
			{	
				if( vit6 == current_via6.end() )
				{
					cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
		            cout << "'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_urx;
				}
				else if( vit6 != current_via6.end() )
				{
					cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->x;
				}
				else
					cout << "VIA6.end()&VIA7.end() Error" << endl;
			}
			else if( vit6 != current_via6.end() && vit7 != current_via7.end() && vit6->x == vit7->x )
			{// VIA7 first
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit7->x;
				vit6++;
			}
			else if( vit6 != current_via6.end() && vit7 != current_via7.end() && vit6->x < vit7->x )
			{
				cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M7*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->x;
			}
			else if( vit6 != current_via6.end() && vit7 != current_via7.end() && vit7->x < vit6->x )
			{
				cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
				cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( vit7->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit7->x;
			}
		}
		else
			cout << "Error position" << endl;
	}
	
	// Check dummy point at the end of a metal
	if( metal_urx == vit6->x || metal_urx == vit7->x )
	{
		counter++;

		cout << "Rm7_" << fixed << setprecision(0) << counter << "\t\t";
		if( metal_urx == vit6->x )
		{
			cout << "Nv7_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
			cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
			cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
					<< metal_width << "u'" << endl;
		}
		else if( metal_urx == vit7->x )
		{
			cout << "Nv7_" << fixed << setprecision(0) << ( vit7->x )*1000 << "_" << ( vit7->y )*1000 << "\t\t";
			cout << "N7_" << fixed << setprecision(0) << ( metal_urx )*1000 << "_" << ( metal_y )*1000 << "\t\t";
			cout <<	"'Rs_M7*" << fixed << setprecision(3) << ( metal_urx - current_position ) << "u/" 
					<< metal_width << "u'" << endl;
		}
		else
			cout << "Missing dummy point" << endl;
	}
}

void Generate_M6( list<via> &current_via5, list<via> &current_via6, float metal_x, float metal_y, 
						float metal_llx, float metal_lly, float metal_urx, float metal_ury )
{
	cout << "* M6 connection" << endl;
	// Same "X" positon sort by "Y"
	current_via5.sort( compare_viay );
	current_via6.sort( compare_viay );
	for( list<via>::iterator it=current_via5.begin(); it!=current_via5.end(); it++ )
		if( ( it->y < metal_lly ) || ( it->y > metal_ury ) )
		{
			it = current_via5.erase( it );
			it--;
		}
	for( list<via>::iterator it=current_via6.begin(); it!=current_via6.end(); it++ )
		if( ( it->y < metal_lly ) || ( it->y > metal_ury ) )
		{
			it = current_via6.erase( it );
			it--;
		}
/*
	for( list<via>::iterator vit6=current_via6.begin(); vit6!=current_via6.end(); vit6++ )
		cout << "Vit6 " << vit6->x << " " << vit6->y << endl;
	for( list<power_source>::iterator pit=current_fp.begin(); pit!=current_fp.end(); pit++ )
		cout << "Pit " << pit->x << " " << pit->y << endl;
*/
	bool start_point = true;
	float current_position = 0;
//	float end_position = 0;
//	float check5_b, check5_e = 0;
//	float check6_b, check6_e = 0;
	float metal_width = metal_urx - metal_llx;

//	if( current_via6.empty() )
//	{
//		check6_b = -1;
//		check6_e = -1;
//	}
//	else
//	{
//		check6_b = current_via6.begin()->y;
//		check6_e = current_via6.rbegin()->y;
//	}
//	if( current_via5.empty() )
//	{
//		check5_b = -1;
//		check5_e = -1;
//	}
//	else
//	{
//		check5_b = current_via5.begin()->y;
//		check5_e = current_via5.rbegin()->y;
//	}
//	int b_type = begintype( metal_lly, check6_b, check5_b );
//	int e_type = endtype( metal_ury, check6_e, check5_b );
//	if( b_type == 1 )
//		current_position = metal_lly;
//	else if( b_type == 2 )
//		current_position = current_via6.begin()->y;
//	else if( b_type == 3 )
//		current_position = current_via5.begin()->y;
//	else
//		cout << "Unexpected begin type" << endl;
//	if( e_type == 1 )
//		end_position = metal_ury;
//	else if( e_type == 2 )
//		end_position = current_via6.rbegin()->y;
//	else if( e_type == 3 )
//		end_position = current_via5.rbegin()->y;
//	else
//		cout << "Unexpected end type" << endl;

	current_position = metal_lly;
	//consider bump and via at same postion
	list<via>::iterator vit5 = current_via5.begin();
	list<via>::iterator vit6 = current_via6.begin();
	while( current_position != metal_ury )
	{
		counter++;
		cout << "Rm6_" << fixed << setprecision(0) << counter << "\t\t";

		if( current_position == metal_lly && start_point == true )
		{
			start_point = false;
			cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_lly )*1000 << "\t\t";

			if( vit6 == current_via6.end() )
			{
				if( vit5 == current_via5.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
					cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit5->y;
				}
			}
			else if( vit5 == current_via5.end() )
			{
				if( vit6 == current_via6.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->y;
				}
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit6->y == vit5->y )
			{// VIA6 first
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
				vit5++;
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit6->y < vit5->y )
			{		
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit5->y < vit6->y )
			{	
				cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit5->y;
			}
		}
		else if( current_position == vit6->y )
		{
			cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";

			// Move to next position
			if( vit6 != current_via6.end() )
				vit6++;
			
			if( vit6 == current_via6.end() )
			{
				if( vit5 == current_via5.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
					cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_ury;
				}
				else if( vit5 != current_via5.end() )
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
					cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit5->y;
				}
				else
					cout << "VIA6.end()&VIA5.end() Error" << endl;
			}
			else if( vit5 == current_via5.end() )
			{
				if( vit6 == current_via6.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
					cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = metal_ury;
				}
				else if( vit6 != current_via6.end() )
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->y;
				}
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit6->y == vit5->y )
			{// VIA6 first
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit6->x - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
				vit5++;
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit6->y < vit5->y )
			{
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
			}
			else if( vit6 != current_via6.end() && vit5 != current_via5.end() && vit5->y < vit6->y )
			{
				cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit5->y;
			}
		}
		else if( current_position == vit5->y )
		{
			cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";

			// Move to next FollowPin
			if( vit5 != current_via5.end() )
				vit5++;

			if( vit5 == current_via5.end() )
			{
				if( vit6 == current_via6.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else if( vit6 != current_via6.end() )
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
					cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit6->y;
				}
				else
					cout << "VIA5.end()&VIA6.end() Error" << endl;
			}
			else if( vit6 == current_via6.end() )
			{
				if( vit5 == current_via5.end() )
				{
					cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
		            cout << "'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
	    	        current_position = metal_ury;
				}
				else if( vit5 != current_via5.end() )
				{
					cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
					cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
							<< metal_width << "u'" << endl;
					current_position = vit5->y;
				}
				else
					cout << "VIA5.end()&VIA6.end() Error" << endl;
			}
			else if( vit5 != current_via5.end() && vit6 != current_via6.end() && vit5->y == vit6->y )
			{// VIA6 first
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
				vit5++;
			}
			else if( vit5 != current_via5.end() && vit6 != current_via6.end() && vit5->y < vit6->y )
			{
				cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
				cout << "'Rs_M6*" << fixed << setprecision(3) << ( vit5->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit5->y;
			}
			else if( vit5 != current_via5.end() && vit6 != current_via6.end() && vit6->y < vit5->y )
			{
				cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
				cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( vit6->y - current_position ) << "u/" 
						<< metal_width << "u'" << endl;
				current_position = vit6->y;
			}
		}
		else
			cout << "Error position" << endl;
	}
	
	// Check dummy point at the end of a metal
	if( metal_ury == vit5->y || metal_ury == vit6->y )
	{
		counter++;

		cout << "Rm6_" << fixed << setprecision(0) << counter << "\t\t";
		if( metal_ury == vit5->y )
		{
			cout << "Nv6_" << fixed << setprecision(0) << ( vit5->x )*1000 << "_" << ( vit5->y )*1000 << "\t\t";
			cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
			cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
					<< metal_width << "u'" << endl;
		}
		else if( metal_ury == vit6->y )
		{
			cout << "Nv6_" << fixed << setprecision(0) << ( vit6->x )*1000 << "_" << ( vit6->y )*1000 << "\t\t";
			cout << "N6_" << fixed << setprecision(0) << ( metal_x )*1000 << "_" << ( metal_ury )*1000 << "\t\t";
			cout <<	"'Rs_M6*" << fixed << setprecision(3) << ( metal_ury - current_position ) << "u/" 
					<< metal_width << "u'" << endl;
		}
		else
			cout << "Missing dummy point" << endl;
	}
}

void Remove_redundant( list<via> &vialist )
{
//	vialist.sort( compare_via_y );
	vialist.sort( compare_via_y_x );
	vialist.unique( same_via_location );

//	for( list<via>::iterator vit1=vialist.begin(); vit1!=vialist.end(); vit1++ )
//		for( list<via>::iterator vit2=vialist.begin(); vit2!=vialist.end(); vit2++ )
//			if( vit1!=vit2 && vit1->x == vit2->x && vit1->y == vit2->y )
//			{
//				vit2 = vialist.erase( vit2 );
//				vit2--;
//			}
}

void Generate_via( list<via> &via6, list<via> &via7, list<via> &via8, list<via> &viardl )
{
	int via_counter = v6_counter;	
	ofstream outFile( "VIA_connection_high.sp", ios::out | ios::app );
	
	outFile << "* VIA6 connection" << endl;
	for( list<via>::iterator vit=via6.begin(); vit!=via6.end(); vit++ )
	{
		outFile << "Rv6_" << via_counter << "\t" 
				<< "Nv6_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv7_" << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t" << "'R_VIA6'" << endl;
		
		via_counter++;
	}
	v6_counter = via_counter;

	via_counter = v7_counter;
	outFile << endl << "* VIA7 connection" << endl;
	for( list<via>::iterator vit=via7.begin(); vit!=via7.end(); vit++ )
	{
		outFile << "Rv7_" << via_counter << "\t" 
				<< "Nv7_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv8_" << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t" << "'R_VIA7'" << endl;
		
		via_counter++;
	}
	v7_counter = via_counter;

	via_counter = v8_counter;
	outFile << endl << "* VIA8 connection" << endl;
	for( list<via>::iterator vit=via8.begin(); vit!=via8.end(); vit++ )
	{
		outFile << "Rv8_" << via_counter << "\t" 
				<< "Nv8_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nv9_" << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t" << "'R_VIA8'" << endl;
		
		via_counter++;
	}
	v8_counter = via_counter;

	via_counter = v9_counter;
	outFile << endl << "* VIARDL connection" << endl;
	for( list<via>::iterator vit=viardl.begin(); vit!=viardl.end(); vit++ )
	{
		outFile << "Rv9_" << via_counter << "\t" 
				<< "Nv9_" << fixed << setprecision(0) << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t"
				<< "Nvm_" << ( vit->x )*1000 << "_" << ( vit->y )*1000 << "\t" << "'R_VIARDL'" << endl;
		
		via_counter++;
	}
	v9_counter = via_counter;
	
	outFile.close();
}

int begintype( float metal, float bump_via, float via_fp )
{
	int type = -1;
	float min = metal;
	
	if( bump_via == -1 )
	{
		if( via_fp == -1 )
			return type = 1;
		else if( via_fp < metal )
			return type = 3;
		else
			return type = 1;
	}
	else if( via_fp == -1 )
	{
		if( bump_via == -1 )
			return type = 1;
		else if( bump_via < metal )
			return type = 2;
		else
			return type = 1;
	}
	else
	{
		if( bump_via < min )
			min = bump_via;
		if( via_fp < min )
			min = via_fp;

		if( min == metal )
			type = 1;
		else if( min == bump_via )
			type = 2;
		else if( min == via_fp )
			type = 3;
	}

	return type;
}

int endtype( float metal, float bump_via, float via_fp )
{
	int type = -1;
	float max = metal;
	
	if( bump_via == -1 )
	{
		if( via_fp == -1 )
			return type = 1;
		else if( via_fp >= metal )
			return type = 3;
		else
			return type = 1;
	}
	else if( via_fp == -1 )
	{
		if( bump_via == -1 )
			return type = 1;
		else if( bump_via >= metal )
			return type = 2;
		else
			return type = 1;
	}
	else
	{
		if( max <= bump_via )
			max = bump_via;
		else if( max <= via_fp )
			max = via_fp;

		if( max == metal )
			type = 1;
		else if( max == bump_via )
			type = 2;
		else if( max == via_fp )
			type = 3;
	}
	
	return type;
}
